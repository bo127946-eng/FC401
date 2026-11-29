#include <stdint.h>
#include <string.h>

#include "tusb.h"

namespace {

// --- Базовые адреса периферии STM32F411CEU6 (RM0383) ---
constexpr uint32_t PERIPH_BASE_ADDR   = 0x40000000UL;
constexpr uint32_t APB1PERIPH_BASE    = PERIPH_BASE_ADDR + 0x00000UL;
constexpr uint32_t APB2PERIPH_BASE    = PERIPH_BASE_ADDR + 0x10000UL;
constexpr uint32_t AHB1PERIPH_BASE    = PERIPH_BASE_ADDR + 0x20000UL;
constexpr uint32_t AHB2PERIPH_BASE    = 0x50000000UL;

constexpr uint32_t GPIOA_BASE_ADDR    = AHB1PERIPH_BASE + 0x0000UL;
constexpr uint32_t GPIOC_BASE_ADDR    = AHB1PERIPH_BASE + 0x0800UL;
constexpr uint32_t RCC_BASE_ADDR      = AHB1PERIPH_BASE + 0x3800UL;
constexpr uint32_t FLASH_R_BASE_ADDR  = AHB1PERIPH_BASE + 0x3C00UL;
constexpr uint32_t PWR_BASE_ADDR      = APB1PERIPH_BASE + 0x7000UL;
constexpr uint32_t SYSCFG_BASE_ADDR   = APB2PERIPH_BASE + 0x3800UL;
constexpr uint32_t USB_OTG_FS_BASE    = AHB2PERIPH_BASE + 0x00000UL;

constexpr uint32_t SCS_BASE_ADDR      = 0xE000E000UL;
constexpr uint32_t SYSTICK_BASE_ADDR  = SCS_BASE_ADDR + 0x0010UL;
constexpr uint32_t NVIC_BASE_ADDR     = SCS_BASE_ADDR + 0x0100UL;

constexpr uint32_t OTG_FS_IRQ_NUM     = 67U;

// Регистры ядра OTG_FS для обхода PA9 (VBUS sense)
constexpr uint32_t OTG_FS_GOTGCTL_OFFSET = 0x0000UL;
constexpr uint32_t OTG_FS_GCCFG_OFFSET  = 0x0038UL;

constexpr uint32_t GOTGCTL_BVALOEN      = (1U << 6);
constexpr uint32_t GOTGCTL_BVALOVAL     = (1U << 7);

constexpr uint32_t GCCFG_PWRDWN         = (1U << 16);
constexpr uint32_t GCCFG_VBDEN          = (1U << 21); // На части ядер/ревизий бит 21 = NOVBUSSENS/VBDEN

struct GpioReg {
    volatile uint32_t MODER;
    volatile uint32_t OTYPER;
    volatile uint32_t OSPEEDR;
    volatile uint32_t PUPDR;
    volatile uint32_t IDR;
    volatile uint32_t ODR;
    volatile uint32_t BSRR;
    volatile uint32_t LCKR;
    volatile uint32_t AFR[2];
};

struct RccReg {
    volatile uint32_t CR;
    volatile uint32_t PLLCFGR;
    volatile uint32_t CFGR;
    volatile uint32_t CIR;
    volatile uint32_t AHB1RSTR;
    volatile uint32_t AHB2RSTR;
    volatile uint32_t AHB3RSTR;
    uint32_t RESERVED0;
    volatile uint32_t APB1RSTR;
    volatile uint32_t APB2RSTR;
    uint32_t RESERVED1[2];
    volatile uint32_t AHB1ENR;
    volatile uint32_t AHB2ENR;
    volatile uint32_t AHB3ENR;
    uint32_t RESERVED2;
    volatile uint32_t APB1ENR;
    volatile uint32_t APB2ENR;
};

struct PwrReg {
    volatile uint32_t CR;
    volatile uint32_t CSR;
};

struct FlashReg {
    volatile uint32_t ACR;
};

struct SyscfgReg {
    volatile uint32_t MEMRMP;
    volatile uint32_t PMC;
    volatile uint32_t EXTICR[4];
    uint32_t RESERVED[2];
    volatile uint32_t CMPCR;
};

struct SysTickReg {
    volatile uint32_t CTRL;
    volatile uint32_t LOAD;
    volatile uint32_t VAL;
    volatile uint32_t CALIB;
};

struct NvicReg {
    volatile uint32_t ISER[8];
    uint32_t RESERVED0[24];
    volatile uint32_t ICER[8];
    uint32_t RESERVED1[24];
    volatile uint32_t ISPR[8];
    uint32_t RESERVED2[24];
    volatile uint32_t ICPR[8];
    uint32_t RESERVED3[24];
    volatile uint32_t IABR[8];
    uint32_t RESERVED4[56];
    volatile uint8_t  IP[240];
};

inline GpioReg*    gpioA()   { return reinterpret_cast<GpioReg*>(GPIOA_BASE_ADDR); }
inline GpioReg*    gpioC()   { return reinterpret_cast<GpioReg*>(GPIOC_BASE_ADDR); }
inline RccReg*     rcc()     { return reinterpret_cast<RccReg*>(RCC_BASE_ADDR); }
inline PwrReg*     pwr()     { return reinterpret_cast<PwrReg*>(PWR_BASE_ADDR); }
inline FlashReg*   flash()   { return reinterpret_cast<FlashReg*>(FLASH_R_BASE_ADDR); }
inline SyscfgReg*  syscfg()  { return reinterpret_cast<SyscfgReg*>(SYSCFG_BASE_ADDR); }
inline SysTickReg* sysTick() { return reinterpret_cast<SysTickReg*>(SYSTICK_BASE_ADDR); }
inline NvicReg*    nvic()    { return reinterpret_cast<NvicReg*>(NVIC_BASE_ADDR); }

inline volatile uint32_t& otgGotgctl() {
    return *reinterpret_cast<volatile uint32_t*>(USB_OTG_FS_BASE + OTG_FS_GOTGCTL_OFFSET);
}

inline volatile uint32_t& otgGccfg() {
    return *reinterpret_cast<volatile uint32_t*>(USB_OTG_FS_BASE + OTG_FS_GCCFG_OFFSET);
}

// --- Битовые маски регистров ---
constexpr uint32_t RCC_CR_HSEON           = (1U << 16);
constexpr uint32_t RCC_CR_HSERDY          = (1U << 17);
constexpr uint32_t RCC_CR_PLLON           = (1U << 24);
constexpr uint32_t RCC_CR_PLLRDY          = (1U << 25);

constexpr uint32_t RCC_PLLCFGR_PLLSRC_HSE = (1U << 22);
constexpr uint32_t RCC_PLLCFGR_PLLM_Pos   = 0U;
constexpr uint32_t RCC_PLLCFGR_PLLN_Pos   = 6U;
constexpr uint32_t RCC_PLLCFGR_PLLP_Pos   = 16U;
constexpr uint32_t RCC_PLLCFGR_PLLQ_Pos   = 24U;

constexpr uint32_t RCC_CFGR_SW_MASK       = (3U << 0);
constexpr uint32_t RCC_CFGR_SW_PLL        = (2U << 0);
constexpr uint32_t RCC_CFGR_SWS_MASK      = (3U << 2);
constexpr uint32_t RCC_CFGR_SWS_PLL       = (2U << 2);
constexpr uint32_t RCC_CFGR_HPRE_MASK     = (0xFU << 4);
constexpr uint32_t RCC_CFGR_HPRE_DIV1     = (0U << 4);
constexpr uint32_t RCC_CFGR_PPRE1_MASK    = (7U << 10);
constexpr uint32_t RCC_CFGR_PPRE1_DIV2    = (4U << 10);
constexpr uint32_t RCC_CFGR_PPRE2_MASK    = (7U << 13);
constexpr uint32_t RCC_CFGR_PPRE2_DIV1    = (0U << 13);

constexpr uint32_t RCC_AHB1ENR_GPIOAEN    = (1U << 0);
constexpr uint32_t RCC_AHB1ENR_GPIOCEN    = (1U << 2);
constexpr uint32_t RCC_AHB2ENR_OTGFSEN    = (1U << 7);
constexpr uint32_t RCC_APB1ENR_PWREN      = (1U << 28);
constexpr uint32_t RCC_APB2ENR_SYSCFGEN   = (1U << 14);

constexpr uint32_t PWR_CR_VOS_SCALE1      = (3U << 14);

constexpr uint32_t FLASH_ACR_LATENCY_3WS  = (3U << 0);
constexpr uint32_t FLASH_ACR_PRFTEN       = (1U << 8);
constexpr uint32_t FLASH_ACR_ICEN         = (1U << 9);
constexpr uint32_t FLASH_ACR_DCEN         = (1U << 10);

constexpr uint32_t SYSTICK_CTRL_ENABLE    = (1U << 0);
constexpr uint32_t SYSTICK_CTRL_TICKINT   = (1U << 1);
constexpr uint32_t SYSTICK_CTRL_CLKSOURCE = (1U << 2);

// --- Параметры устройства XFire и HID 64B IN/OUT ---
constexpr uint8_t  XFIRE_EP_SIZE = 64U;
constexpr uint16_t XFIRE_VID     = 0x1209U;
constexpr uint16_t XFIRE_PID     = 0xAF11U;

// Black Pill: LED на PC13 (активный низкий уровень: 0 = горит, 1 = погашен)
constexpr uint32_t LED_PIN_NUM   = 13U;
constexpr uint32_t LED_PIN_MASK  = (1U << LED_PIN_NUM);

enum StringDescId : uint8_t {
    STRID_LANGID = 0U,
    STRID_MANUFACTURER,
    STRID_PRODUCT,
    STRID_SERIAL
};

constexpr const char* kXfireManufacturer = "XFire";
constexpr const char* kXfireProduct      = "XFire";
constexpr const char* kXfireSerial       = "XFIRE-F411-01";

// HID Report Descriptor: Vendor Defined (0xFF00), 64 байта IN и 64 байта OUT, без Report ID
constexpr uint8_t kXfireHidReportDesc[] = {
    0x06, 0x00, 0xFF,       // Usage Page (Vendor Defined 0xFF00)
    0x09, 0x01,             // Usage (0x01)
    0xA1, 0x01,             // Collection (Application)

    // IN Report: 64 байта (Device -> Host)
    0x09, 0x02,             //   Usage (0x02)
    0x15, 0x00,             //   Logical Minimum (0)
    0x26, 0xFF, 0x00,       //   Logical Maximum (255)
    0x75, 0x08,             //   Report Size (8 bits)
    0x95, XFIRE_EP_SIZE,    //   Report Count (64)
    0x81, 0x02,             //   Input (Data, Var, Abs)

    // OUT Report: 64 байта (Host -> Device)
    0x09, 0x03,             //   Usage (0x03)
    0x15, 0x00,             //   Logical Minimum (0)
    0x26, 0xFF, 0x00,       //   Logical Maximum (255)
    0x75, 0x08,             //   Report Size (8 bits)
    0x95, XFIRE_EP_SIZE,    //   Report Count (64)
    0x91, 0x02,             //   Output (Data, Var, Abs)

    0xC0                    // End Collection
};

constexpr tusb_desc_device_t kXfireDeviceDesc = {
    .bLength            = sizeof(tusb_desc_device_t),
    .bDescriptorType    = TUSB_DESC_DEVICE,
    .bcdUSB             = 0x0200U,
    .bDeviceClass       = 0x00U,
    .bDeviceSubClass    = 0x00U,
    .bDeviceProtocol    = 0x00U,
    .bMaxPacketSize0    = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor           = XFIRE_VID,
    .idProduct          = XFIRE_PID,
    .bcdDevice          = 0x0100U,
    .iManufacturer      = STRID_MANUFACTURER,
    .iProduct           = STRID_PRODUCT,
    .iSerialNumber      = STRID_SERIAL,
    .bNumConfigurations = 0x01U
};

constexpr uint8_t  EPNUM_XFIRE_HID_OUT = 0x01U;
constexpr uint8_t  EPNUM_XFIRE_HID_IN  = 0x81U;
constexpr uint16_t XFIRE_CONFIG_LEN    = TUD_CONFIG_DESC_LEN + TUD_HID_INOUT_DESC_LEN;

constexpr uint8_t kXfireConfigDesc[] = {
    TUD_CONFIG_DESCRIPTOR(1U, 1U, 0U, XFIRE_CONFIG_LEN, 0x00U, 100U),
    TUD_HID_INOUT_DESCRIPTOR(0U, STRID_PRODUCT, HID_ITF_PROTOCOL_NONE,
                             sizeof(kXfireHidReportDesc), EPNUM_XFIRE_HID_OUT,
                             EPNUM_XFIRE_HID_IN, XFIRE_EP_SIZE, 1U)
};

volatile uint32_t g_tickMs = 0U;
uint8_t  g_rxPacket[XFIRE_EP_SIZE] = {0};
uint8_t  g_txPacket[XFIRE_EP_SIZE] = {0};
volatile bool g_rxReady = false;
uint32_t g_txCounter = 0U;
uint16_t g_strDescBuf[64] = {0};

inline uint32_t enterCritical() {
    uint32_t primask = 0U;
    __asm volatile("mrs %0, primask" : "=r"(primask) : : "memory");
    __asm volatile("cpsid i" : : : "memory");
    return primask;
}

inline void exitCritical(uint32_t primask) {
    __asm volatile("msr primask, %0" : : "r"(primask) : "memory");
}

inline void nopDelay() {
    __asm volatile("nop");
}

inline void ledOn() {
    gpioC()->BSRR = (LED_PIN_MASK << 16U);
}

inline void ledOff() {
    gpioC()->BSRR = LED_PIN_MASK;
}

uint32_t getTickMs() {
    return g_tickMs;
}

void delayMs(uint32_t ms) {
    const uint32_t start = getTickMs();
    while ((getTickMs() - start) < ms) {
        nopDelay();
    }
}

void enableOtgFsInterrupt() {
    nvic()->IP[OTG_FS_IRQ_NUM] = static_cast<uint8_t>(5U << 4);
    nvic()->ISER[OTG_FS_IRQ_NUM >> 5U] = (1U << (OTG_FS_IRQ_NUM & 31U));
}

// Отключаем зависимость от PA9 (VBUS):
// - принудительно разрешаем и выставляем B-session valid (BVALOEN | BVALOVAL)
// - включаем питание PHY (PWRDWN) и отключаем VBUS sensing на PA9
void ignoreVbusPa9() {
    otgGotgctl() |= (GOTGCTL_BVALOEN | GOTGCTL_BVALOVAL);
    otgGccfg() |= GCCFG_PWRDWN;
    otgGccfg() &= ~GCCFG_VBDEN;
}

// Кварц HSE 25 МГц -> /25 = 1 МГц -> *192 = 192 МГц VCO
// SYSCLK = 192 / 2 = 96 МГц; USB OTG FS = 192 / 4 = 48 МГц
void configureClock25Mhz() {
    rcc()->APB1ENR |= RCC_APB1ENR_PWREN;
    (void)rcc()->APB1ENR;
    pwr()->CR |= PWR_CR_VOS_SCALE1;

    rcc()->CR |= RCC_CR_HSEON;
    while ((rcc()->CR & RCC_CR_HSERDY) == 0U) {
    }

    rcc()->PLLCFGR = (25U << RCC_PLLCFGR_PLLM_Pos) |
                     (192U << RCC_PLLCFGR_PLLN_Pos) |
                     (0U << RCC_PLLCFGR_PLLP_Pos) |
                     RCC_PLLCFGR_PLLSRC_HSE |
                     (4U << RCC_PLLCFGR_PLLQ_Pos);

    rcc()->CR |= RCC_CR_PLLON;
    while ((rcc()->CR & RCC_CR_PLLRDY) == 0U) {
    }

    flash()->ACR = FLASH_ACR_ICEN | FLASH_ACR_DCEN | FLASH_ACR_PRFTEN | FLASH_ACR_LATENCY_3WS;

    rcc()->CFGR &= ~(RCC_CFGR_HPRE_MASK | RCC_CFGR_PPRE1_MASK | RCC_CFGR_PPRE2_MASK);
    rcc()->CFGR |= (RCC_CFGR_HPRE_DIV1 | RCC_CFGR_PPRE1_DIV2 | RCC_CFGR_PPRE2_DIV1);

    rcc()->CFGR &= ~RCC_CFGR_SW_MASK;
    rcc()->CFGR |= RCC_CFGR_SW_PLL;
    while ((rcc()->CFGR & RCC_CFGR_SWS_MASK) != RCC_CFGR_SWS_PLL) {
    }
}

void configureSysTick96Mhz() {
    sysTick()->LOAD = (96000000U / 1000U) - 1U;
    sysTick()->VAL  = 0U;
    sysTick()->CTRL = SYSTICK_CTRL_CLKSOURCE |
                      SYSTICK_CTRL_TICKINT   |
                      SYSTICK_CTRL_ENABLE;
}

void configureGpio() {
    rcc()->AHB1ENR |= (RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOCEN);
    (void)rcc()->AHB1ENR;

    // PC13 как push-pull выход
    gpioC()->MODER &= ~(3U << (LED_PIN_NUM * 2U));
    gpioC()->MODER |=  (1U << (LED_PIN_NUM * 2U));
    gpioC()->OTYPER &= ~LED_PIN_MASK;
    gpioC()->OSPEEDR &= ~(3U << (LED_PIN_NUM * 2U));
    gpioC()->OSPEEDR |=  (1U << (LED_PIN_NUM * 2U));
    gpioC()->PUPDR &= ~(3U << (LED_PIN_NUM * 2U));

    // PA9 (VBUS): оставляем в режиме входа (00) без подтяжек (00), чтобы не мешал
    gpioA()->MODER &= ~(3U << (9U * 2U));
    gpioA()->PUPDR &= ~(3U << (9U * 2U));

    // PA11 (USB_DM) и PA12 (USB_DP) в режим AF10 (OTG_FS)
    for (uint32_t pin = 11U; pin <= 12U; ++pin) {
        gpioA()->MODER &= ~(3U << (pin * 2U));
        gpioA()->MODER |=  (2U << (pin * 2U));
        gpioA()->OTYPER &= ~(1U << pin);
        gpioA()->OSPEEDR &= ~(3U << (pin * 2U));
        gpioA()->OSPEEDR |=  (3U << (pin * 2U));
        gpioA()->PUPDR &= ~(3U << (pin * 2U));

        gpioA()->AFR[1] &= ~(0xFU << ((pin - 8U) * 4U));
        gpioA()->AFR[1] |=  (10U << ((pin - 8U) * 4U));
    }
}

void initXfireUsbHid() {
    rcc()->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
    (void)rcc()->APB2ENR;
    (void)syscfg()->MEMRMP;

    rcc()->AHB2ENR |= RCC_AHB2ENR_OTGFSEN;
    (void)rcc()->AHB2ENR;

    enableOtgFsInterrupt();
    tud_init(BOARD_TUD_RHPORT);
    ignoreVbusPa9();
}

void captureOutPacket(const uint8_t* data, uint16_t len) {
    if (data == nullptr || len == 0U) {
        return;
    }
    const size_t n = (len < XFIRE_EP_SIZE) ? static_cast<size_t>(len) : XFIRE_EP_SIZE;
    memset(g_rxPacket, 0, XFIRE_EP_SIZE);
    memcpy(g_rxPacket, data, n);
    g_rxReady = true;
}

void prepareInPacket(const uint8_t* rxData, uint8_t* txData) {
    memset(txData, 0, XFIRE_EP_SIZE);

    txData[0] = static_cast<uint8_t>('X');
    txData[1] = static_cast<uint8_t>('F');
    txData[2] = static_cast<uint8_t>((g_txCounter >> 24) & 0xFFU);
    txData[3] = static_cast<uint8_t>((g_txCounter >> 16) & 0xFFU);
    txData[4] = static_cast<uint8_t>((g_txCounter >> 8) & 0xFFU);
    txData[5] = static_cast<uint8_t>(g_txCounter & 0xFFU);

    for (size_t i = 6U; i < XFIRE_EP_SIZE; ++i) {
        txData[i] = static_cast<uint8_t>(rxData[i] ^ 0xA5U);
    }

    ++g_txCounter;
}

} // namespace

extern "C" void SysTick_Handler(void) {
    ++g_tickMs;
}

extern "C" void OTG_FS_IRQHandler(void) {
    tud_int_handler(BOARD_TUD_RHPORT);
}

extern "C" uint8_t const* tud_descriptor_device_cb(void) {
    return reinterpret_cast<uint8_t const*>(&kXfireDeviceDesc);
}

extern "C" uint8_t const* tud_descriptor_configuration_cb(uint8_t index) {
    (void)index;
    return kXfireConfigDesc;
}

extern "C" uint8_t const* tud_descriptor_hid_report_desc_cb(uint8_t instance) {
    (void)instance;
    return kXfireHidReportDesc;
}

extern "C" uint16_t const* tud_descriptor_string_cb(uint8_t index, uint16_t langid) {
    (void)langid;

    if (index == STRID_LANGID) {
        g_strDescBuf[0] = static_cast<uint16_t>((TUSB_DESC_STRING << 8U) | 4U);
        g_strDescBuf[1] = 0x0409U;
        return g_strDescBuf;
    }

    const char* text = nullptr;
    switch (index) {
        case STRID_MANUFACTURER:
            text = kXfireManufacturer;
            break;
        case STRID_PRODUCT:
            text = kXfireProduct;
            break;
        case STRID_SERIAL:
            text = kXfireSerial;
            break;
        default:
            return nullptr;
    }

    size_t len = strlen(text);
    if (len > 62U) {
        len = 62U;
    }

    g_strDescBuf[0] = static_cast<uint16_t>((TUSB_DESC_STRING << 8U) | (2U * len + 2U));
    for (size_t i = 0U; i < len; ++i) {
        g_strDescBuf[1U + i] = static_cast<uint8_t>(text[i]);
    }
    return g_strDescBuf;
}

extern "C" void tud_hid_report_received_cb(uint8_t instance, uint8_t report_id,
                                           uint8_t const* buffer, uint16_t bufsize) {
    (void)instance;
    (void)report_id;
    captureOutPacket(buffer, bufsize);
}

extern "C" void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id,
                                      hid_report_type_t report_type,
                                      uint8_t const* buffer, uint16_t bufsize) {
    (void)instance;
    (void)report_id;
    (void)report_type;
    captureOutPacket(buffer, bufsize);
}

extern "C" uint16_t tud_hid_get_report_cb(uint8_t instance, uint8_t report_id,
                                          hid_report_type_t report_type,
                                          uint8_t* buffer, uint16_t reqlen) {
    (void)instance;
    (void)report_id;
    (void)report_type;

    if (buffer == nullptr || reqlen == 0U) {
        return 0U;
    }
    const size_t n = (reqlen < XFIRE_EP_SIZE) ? static_cast<size_t>(reqlen) : XFIRE_EP_SIZE;
    memcpy(buffer, g_txPacket, n);
    return static_cast<uint16_t>(n);
}

int main(void) {
    configureClock25Mhz();
    configureSysTick96Mhz();
    configureGpio();

    // 1. 1 секунда в самом начале — светодиод горит
    ledOn();
    delayMs(1000U);

    // 2. 1 секунда — тушим светодиод
    ledOff();
    delayMs(1000U);

    // 3. Инициализация HID ("XFire") без зависимости от PA9 (VBUS)
    initXfireUsbHid();

    while (true) {
        tud_task();
        ignoreVbusPa9();

        // 4. Если телефон/хост определил и смонтировал устройство — снова загорается светодиод
        if (tud_mounted()) {
            ledOn();
        } else {
            ledOff();
        }

        if (g_rxReady) {
            const uint32_t primask = enterCritical();
            uint8_t rxCopy[XFIRE_EP_SIZE];
            memcpy(rxCopy, g_rxPacket, XFIRE_EP_SIZE);
            g_rxReady = false;
            exitCritical(primask);

            prepareInPacket(rxCopy, g_txPacket);

            if (tud_hid_ready()) {
                tud_hid_report(0U, g_txPacket, XFIRE_EP_SIZE);
            }
        }
    }
}
