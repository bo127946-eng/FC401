#include <cstdint>
#include <cstring>

#include "stm32f4xx.h"
#include "tusb.h"

namespace {

constexpr uint8_t  XFIRE_EP_SIZE = 64U;
constexpr uint16_t XFIRE_VID     = 0x1209U;
constexpr uint16_t XFIRE_PID     = 0xAF11U;

// На Black Pill встроенный светодиод на PC13: LOW = горит, HIGH = выключен
constexpr uint32_t LED_PIN_NUM  = 13U;
constexpr uint32_t LED_PIN_MASK = (1U << LED_PIN_NUM);

enum StringDescId : uint8_t {
    STRID_LANGID = 0U,
    STRID_MANUFACTURER,
    STRID_PRODUCT,
    STRID_SERIAL
};

constexpr const char* kXfireManufacturer = "XFire";
constexpr const char* kXfireProduct      = "XFire";
constexpr const char* kXfireSerial       = "XFIRE-F411-01";

// HID Report Descriptor: 64 байта IN и 64 байта OUT, без Report ID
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
    // Config number, interface count, string index, total length, attribute, power in mA
    TUD_CONFIG_DESCRIPTOR(1U, 1U, 0U, XFIRE_CONFIG_LEN, 0x00U, 100U),
    // Interface number, string index, protocol, report descriptor len, EP Out, EP In, EP size, polling ms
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

inline void ledOn() {
    GPIOC->BSRR = (LED_PIN_MASK << 16U);
}

inline void ledOff() {
    GPIOC->BSRR = LED_PIN_MASK;
}

uint32_t getTickMs() {
    return g_tickMs;
}

void delayMs(uint32_t ms) {
    const uint32_t start = getTickMs();
    while ((getTickMs() - start) < ms) {
        __NOP();
    }
}

void configureClock25Mhz() {
    // Включаем тактирование блока питания PWR и задаём Scale 1 (до 100 МГц на F411)
    RCC->APB1ENR |= RCC_APB1ENR_PWREN;
    PWR->CR |= PWR_CR_VOS;

    // Включаем внешний кварц HSE (25 МГц)
    RCC->CR |= RCC_CR_HSEON;
    while ((RCC->CR & RCC_CR_HSERDY) == 0U) {
    }

    // PLL: HSE 25 МГц / PLLM(25) * PLLN(192) = 192 МГц VCO
    // SYSCLK = 192 / PLLP(/2) = 96 МГц; USB OTG FS = 192 / PLLQ(/4) = 48 МГц
    RCC->PLLCFGR = (25U << RCC_PLLCFGR_PLLM_Pos) |
                   (192U << RCC_PLLCFGR_PLLN_Pos) |
                   (0U << RCC_PLLCFGR_PLLP_Pos) |
                   RCC_PLLCFGR_PLLSRC_HSE |
                   (4U << RCC_PLLCFGR_PLLQ_Pos);

    RCC->CR |= RCC_CR_PLLON;
    while ((RCC->CR & RCC_CR_PLLRDY) == 0U) {
    }

    // Настройка Flash latency (3 wait states для 96 МГц) и кэшей
    FLASH->ACR = FLASH_ACR_ICEN | FLASH_ACR_DCEN | FLASH_ACR_PRFTEN | FLASH_ACR_LATENCY_3WS;

    // Предделители шин: AHB = /1 (96 МГц), APB1 = /2 (48 МГц), APB2 = /1 (96 МГц)
    RCC->CFGR &= ~(RCC_CFGR_HPRE | RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2);
    RCC->CFGR |= RCC_CFGR_HPRE_DIV1 | RCC_CFGR_PPRE1_DIV2 | RCC_CFGR_PPRE2_DIV1;

    // Переключаем системный тактовый сигнал на PLL
    RCC->CFGR &= ~RCC_CFGR_SW;
    RCC->CFGR |= RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) {
    }
}

void configureSysTick96Mhz() {
    SysTick->LOAD = (96000000U / 1000U) - 1U;
    SysTick->VAL  = 0U;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk |
                    SysTick_CTRL_TICKINT_Msk   |
                    SysTick_CTRL_ENABLE_Msk;
}

void configureGpio() {
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOCEN;

    // PC13 как push-pull выход
    GPIOC->MODER &= ~(3U << (LED_PIN_NUM * 2U));
    GPIOC->MODER |=  (1U << (LED_PIN_NUM * 2U));
    GPIOC->OTYPER &= ~LED_PIN_MASK;
    GPIOC->OSPEEDR &= ~(3U << (LED_PIN_NUM * 2U));
    GPIOC->OSPEEDR |=  (1U << (LED_PIN_NUM * 2U));
    GPIOC->PUPDR &= ~(3U << (LED_PIN_NUM * 2U));

    // PA11 (USB_DM) и PA12 (USB_DP) в режим AF10 (OTG_FS)
    for (uint32_t pin = 11U; pin <= 12U; ++pin) {
        GPIOA->MODER &= ~(3U << (pin * 2U));
        GPIOA->MODER |=  (2U << (pin * 2U));
        GPIOA->OTYPER &= ~(1U << pin);
        GPIOA->OSPEEDR &= ~(3U << (pin * 2U));
        GPIOA->OSPEEDR |=  (3U << (pin * 2U));
        GPIOA->PUPDR &= ~(3U << (pin * 2U));

        GPIOA->AFR[1] &= ~(0xFU << ((pin - 8U) * 4U));
        GPIOA->AFR[1] |=  (10U << ((pin - 8U) * 4U));
    }
}

void initXfireUsbHid() {
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
    RCC->AHB2ENR |= RCC_AHB2ENR_OTGFSEN;

    NVIC_SetPriority(OTG_FS_IRQn, 5U);
    NVIC_EnableIRQ(OTG_FS_IRQn);

    tud_init(BOARD_TUD_RHPORT);
}

void captureOutPacket(const uint8_t* data, uint16_t len) {
    if (data == nullptr || len == 0U) {
        return;
    }
    const size_t n = (len < XFIRE_EP_SIZE) ? static_cast<size_t>(len) : XFIRE_EP_SIZE;
    std::memset(g_rxPacket, 0, XFIRE_EP_SIZE);
    std::memcpy(g_rxPacket, data, n);
    g_rxReady = true;
}

void prepareInPacket(const uint8_t* rxData, uint8_t* txData) {
    std::memset(txData, 0, XFIRE_EP_SIZE);

    // Заголовок ответа XFire + 32-битный счётчик пакетов
    txData[0] = static_cast<uint8_t>('X');
    txData[1] = static_cast<uint8_t>('F');
    txData[2] = static_cast<uint8_t>((g_txCounter >> 24) & 0xFFU);
    txData[3] = static_cast<uint8_t>((g_txCounter >> 16) & 0xFFU);
    txData[4] = static_cast<uint8_t>((g_txCounter >> 8) & 0xFFU);
    txData[5] = static_cast<uint8_t>(g_txCounter & 0xFFU);

    // Полезная нагрузка (байты 6..63)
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

    size_t len = std::strlen(text);
    if (len > 62U) {
        len = 62U;
    }

    g_strDescBuf[0] = static_cast<uint16_t>((TUSB_DESC_STRING << 8U) | (2U * len + 2U));
    for (size_t i = 0U; i < len; ++i) {
        g_strDescBuf[1U + i] = static_cast<uint8_t>(text[i]);
    }
    return g_strDescBuf;
}

// Приём 64-байтного OUT-пакета с Interrupt OUT endpoint
extern "C" void tud_hid_report_received_cb(uint8_t instance, uint8_t report_id,
                                           uint8_t const* buffer, uint16_t bufsize) {
    (void)instance;
    (void)report_id;
    captureOutPacket(buffer, bufsize);
}

// Приём SET_REPORT по Control endpoint (EP0)
extern "C" void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id,
                                      hid_report_type_t report_type,
                                      uint8_t const* buffer, uint16_t bufsize) {
    (void)instance;
    (void)report_id;
    (void)report_type;
    captureOutPacket(buffer, bufsize);
}

// Ответ на GET_REPORT по Control endpoint (EP0)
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
    std::memcpy(buffer, g_txPacket, n);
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

    // 3. Инициализация USB HID ("XFire")
    initXfireUsbHid();

    while (true) {
        tud_task();

        // 4. Если телефон/хост определил и смонтировал устройство — снова загорается светодиод
        if (tud_mounted()) {
            ledOn();
        } else {
            ledOff();
        }

        if (g_rxReady) {
            __disable_irq();
            uint8_t rxCopy[XFIRE_EP_SIZE];
            std::memcpy(rxCopy, g_rxPacket, XFIRE_EP_SIZE);
            g_rxReady = false;
            __enable_irq();

            prepareInPacket(rxCopy, g_txPacket);

            if (tud_hid_ready()) {
                tud_hid_report(0U, g_txPacket, XFIRE_EP_SIZE);
            }
        }
    }
}
