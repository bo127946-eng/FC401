#include <stdint.h>
#include <string.h>

extern "C" {
    extern uint32_t _estack;
    extern uint32_t _sidata;
    extern uint32_t _sdata;
    extern uint32_t _edata;
    extern uint32_t _sbss;
    extern uint32_t _ebss;

    void Reset_Handler(void);
    void SystemInit(void);
    void Default_Handler(void);

    void NMI_Handler(void)        __attribute__((weak, alias("Default_Handler")));
    void HardFault_Handler(void)  __attribute__((weak, alias("Default_Handler")));
    void MemManage_Handler(void)  __attribute__((weak, alias("Default_Handler")));
    void BusFault_Handler(void)   __attribute__((weak, alias("Default_Handler")));
    void UsageFault_Handler(void) __attribute__((weak, alias("Default_Handler")));
    void SVC_Handler(void)        __attribute__((weak, alias("Default_Handler")));
    void DebugMon_Handler(void)   __attribute__((weak, alias("Default_Handler")));
    void PendSV_Handler(void)     __attribute__((weak, alias("Default_Handler")));
    void SysTick_Handler(void);
    void OTG_FS_IRQHandler(void);
}

int main(void);

namespace {

// Зафиксировано 25 МГц для кварца HSE
constexpr uint32_t HSE_CRYSTAL_MHZ    = 25U;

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
constexpr uint32_t RTC_BASE_ADDR      = APB1PERIPH_BASE + 0x2800UL;
constexpr uint32_t USB_OTG_FS_BASE    = AHB2PERIPH_BASE + 0x00000UL;

constexpr uint32_t SCS_BASE_ADDR      = 0xE000E000UL;
constexpr uint32_t SCB_VTOR_ADDR      = SCS_BASE_ADDR + 0x0D08UL;
constexpr uint32_t SYSTICK_BASE_ADDR  = SCS_BASE_ADDR + 0x0010UL;
constexpr uint32_t NVIC_BASE_ADDR     = SCS_BASE_ADDR + 0x0100UL;

constexpr uint32_t OTG_FS_IRQ_NUM     = 67U;

constexpr uint32_t OTG_GOTGCTL_OFF    = 0x0000UL;
constexpr uint32_t OTG_GAHBCFG_OFF    = 0x0008UL;
constexpr uint32_t OTG_GUSBCFG_OFF    = 0x000CUL;
constexpr uint32_t OTG_GRSTCTL_OFF    = 0x0010UL;
constexpr uint32_t OTG_GINTSTS_OFF    = 0x0014UL;
constexpr uint32_t OTG_GINTMSK_OFF    = 0x0018UL;
constexpr uint32_t OTG_GRXSTSP_OFF    = 0x001CUL;
constexpr uint32_t OTG_GRXFSIZ_OFF    = 0x0024UL;
constexpr uint32_t OTG_DIEPTXF0_OFF   = 0x0028UL;
constexpr uint32_t OTG_GCCFG_OFF      = 0x0038UL;
constexpr uint32_t OTG_DIEPTXF1_OFF   = 0x0104UL;

constexpr uint32_t OTG_DCFG_OFF       = 0x0800UL;
constexpr uint32_t OTG_DCTL_OFF       = 0x0804UL;
constexpr uint32_t OTG_DIEPMSK_OFF    = 0x0810UL;
constexpr uint32_t OTG_DOEPMSK_OFF    = 0x0814UL;
constexpr uint32_t OTG_DAINT_OFF      = 0x0818UL;
constexpr uint32_t OTG_DAINTMSK_OFF   = 0x081CUL;

constexpr uint32_t OTG_DIEPCTL0_OFF   = 0x0900UL;
constexpr uint32_t OTG_DIEPINT0_OFF   = 0x0908UL;
constexpr uint32_t OTG_DIEPTSIZ0_OFF  = 0x0910UL;
constexpr uint32_t OTG_DIEPCTL1_OFF   = 0x0920UL;
constexpr uint32_t OTG_DIEPINT1_OFF   = 0x0928UL;
constexpr uint32_t OTG_DIEPTSIZ1_OFF  = 0x0930UL;

constexpr uint32_t OTG_DOEPCTL0_OFF   = 0x0B00UL;
constexpr uint32_t OTG_DOEPINT0_OFF   = 0x0B08UL;
constexpr uint32_t OTG_DOEPTSIZ0_OFF  = 0x0B10UL;
constexpr uint32_t OTG_DOEPCTL1_OFF   = 0x0B20UL;
constexpr uint32_t OTG_DOEPINT1_OFF   = 0x0B28UL;
constexpr uint32_t OTG_DOEPTSIZ1_OFF  = 0x0B30UL;

constexpr uint32_t OTG_FIFO0_OFF      = 0x1000UL;
constexpr uint32_t OTG_FIFO1_OFF      = 0x2000UL;

constexpr uint32_t GOTGCTL_BVALOEN    = (1U << 6);
constexpr uint32_t GOTGCTL_BVALOVAL   = (1U << 7);

constexpr uint32_t GAHBCFG_GINTMSK    = (1U << 0);
constexpr uint32_t GAHBCFG_TXFELVL    = (1U << 7);

constexpr uint32_t GUSBCFG_TOCAL_MASK = (7U << 0);
constexpr uint32_t GUSBCFG_PHYSEL     = (1U << 6);
constexpr uint32_t GUSBCFG_TRDT_16BIT = (6U << 10);
constexpr uint32_t GUSBCFG_FDMOD      = (1U << 30);

constexpr uint32_t GRSTCTL_CSRST      = (1U << 0);
constexpr uint32_t GRSTCTL_RXFFLSH    = (1U << 4);
constexpr uint32_t GRSTCTL_TXFFLSH    = (1U << 5);

constexpr uint32_t GINT_RXFLVL        = (1U << 4);
constexpr uint32_t GINT_USBSUSP       = (1U << 11);
constexpr uint32_t GINT_USBRST        = (1U << 12);
constexpr uint32_t GINT_ENUMDNE       = (1U << 13);
constexpr uint32_t GINT_IEPINT        = (1U << 18);
constexpr uint32_t GINT_OEPINT        = (1U << 19);
constexpr uint32_t GINT_WKUPIINT      = (1U << 31);

constexpr uint32_t GCCFG_PWRDWN       = (1U << 16);
constexpr uint32_t GCCFG_VBDEN        = (1U << 21);

constexpr uint32_t DCTL_SDIS          = (1U << 1);

constexpr uint32_t DIEPCTL_USBAEP     = (1U << 15);
constexpr uint32_t DIEPCTL_EPTYP_INTR = (3U << 18);
constexpr uint32_t DIEPCTL_STALL      = (1U << 21);
constexpr uint32_t DIEPCTL_SD0PID     = (1U << 28);
constexpr uint32_t DIEPCTL_SNAK       = (1U << 27);
constexpr uint32_t DIEPCTL_CNAK       = (1U << 26);
constexpr uint32_t DIEPCTL_EPENA      = (1U << 31);

constexpr uint32_t DOEPCTL_USBAEP     = (1U << 15);
constexpr uint32_t DOEPCTL_EPTYP_INTR = (3U << 18);
constexpr uint32_t DOEPCTL_STALL      = (1U << 21);
constexpr uint32_t DOEPCTL_SD0PID     = (1U << 28);
constexpr uint32_t DOEPCTL_CNAK       = (1U << 26);
constexpr uint32_t DOEPCTL_EPENA      = (1U << 31);

constexpr uint32_t DIEPINT_XFRC       = (1U << 0);
constexpr uint32_t DOEPINT_XFRC       = (1U << 0);
constexpr uint32_t DOEPINT_STUP       = (1U << 3);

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
    uint32_t RESERVED3[2];
    volatile uint32_t AHB1LPENR;
    volatile uint32_t AHB2LPENR;
    volatile uint32_t AHB3LPENR;
    uint32_t RESERVED4;
    volatile uint32_t APB1LPENR;
    volatile uint32_t APB2LPENR;
    uint32_t RESERVED5[2];
    volatile uint32_t BDCR;
    volatile uint32_t CSR;
};

struct PwrReg {
    volatile uint32_t CR;
    volatile uint32_t CSR;
};

struct RtcReg {
    volatile uint32_t TR;
    volatile uint32_t DR;
    volatile uint32_t CR;
    volatile uint32_t ISR;
    volatile uint32_t PRER;
    volatile uint32_t WUTR;
    volatile uint32_t CALIBR;
    volatile uint32_t ALRMAR;
    volatile uint32_t ALRMBR;
    volatile uint32_t WPR;
    volatile uint32_t SSR;
};

struct FlashReg {
    volatile uint32_t ACR;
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
inline RtcReg*     rtc()     { return reinterpret_cast<RtcReg*>(RTC_BASE_ADDR); }
inline FlashReg*   flash()   { return reinterpret_cast<FlashReg*>(FLASH_R_BASE_ADDR); }
inline SysTickReg* sysTick() { return reinterpret_cast<SysTickReg*>(SYSTICK_BASE_ADDR); }
inline NvicReg*    nvic()    { return reinterpret_cast<NvicReg*>(NVIC_BASE_ADDR); }

inline volatile uint32_t& otgReg(uint32_t offset) {
    return *reinterpret_cast<volatile uint32_t*>(USB_OTG_FS_BASE + offset);
}

inline volatile uint32_t& otgFifo(uint32_t epNum) {
    const uint32_t base = USB_OTG_FS_BASE + ((epNum == 0U) ? OTG_FIFO0_OFF : OTG_FIFO1_OFF);
    return *reinterpret_cast<volatile uint32_t*>(base);
}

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
constexpr uint32_t RCC_CFGR_SW_HSI        = (0U << 0);
constexpr uint32_t RCC_CFGR_SW_PLL        = (2U << 0);
constexpr uint32_t RCC_CFGR_SWS_MASK      = (3U << 2);
constexpr uint32_t RCC_CFGR_SWS_HSI       = (0U << 2);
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

constexpr uint32_t PWR_CR_DBP             = (1U << 8);
constexpr uint32_t PWR_CR_VOS_SCALE1      = (3U << 14);

constexpr uint32_t RCC_BDCR_LSEON         = (1U << 0);
constexpr uint32_t RCC_BDCR_LSERDY        = (1U << 1);
constexpr uint32_t RCC_BDCR_RTCSEL_LSE    = (1U << 8);
constexpr uint32_t RCC_BDCR_RTCEN         = (1U << 15);

constexpr uint32_t RTC_ISR_INIT           = (1U << 7);
constexpr uint32_t RTC_ISR_INITF          = (1U << 6);
constexpr uint32_t RTC_ISR_RSF            = (1U << 5);

constexpr uint32_t FLASH_ACR_LATENCY_3WS  = (3U << 0);
constexpr uint32_t FLASH_ACR_PRFTEN       = (1U << 8);
constexpr uint32_t FLASH_ACR_ICEN         = (1U << 9);
constexpr uint32_t FLASH_ACR_DCEN         = (1U << 10);

constexpr uint32_t SYSTICK_CTRL_ENABLE    = (1U << 0);
constexpr uint32_t SYSTICK_CTRL_TICKINT   = (1U << 1);
constexpr uint32_t SYSTICK_CTRL_CLKSOURCE = (1U << 2);

constexpr uint8_t  XFIRE_EP_SIZE = 64U;
constexpr uint16_t XFIRE_VID     = 0x1209U;
constexpr uint16_t XFIRE_PID     = 0xAF11U;

constexpr uint32_t LED_PIN_NUM   = 13U;
constexpr uint32_t LED_PIN_MASK  = (1U << LED_PIN_NUM);

constexpr uint32_t STEP_INTERVAL_MS = 500U;
constexpr uint32_t SERIES_PAUSE_MS  = 1500U;

constexpr uint8_t kXfireHidReportDesc[] = {
    0x06, 0x00, 0xFF,
    0x09, 0x01,
    0xA1, 0x01,

    0x09, 0x02,
    0x15, 0x00,
    0x26, 0xFF, 0x00,
    0x75, 0x08,
    0x95, XFIRE_EP_SIZE,
    0x81, 0x02,

    0x09, 0x03,
    0x15, 0x00,
    0x26, 0xFF, 0x00,
    0x75, 0x08,
    0x95, XFIRE_EP_SIZE,
    0x91, 0x02,

    0xC0
};

constexpr uint16_t kHidReportDescLen = sizeof(kXfireHidReportDesc);
constexpr uint16_t kConfigTotalLen   = 9U + 9U + 9U + 7U + 7U;

constexpr uint8_t kDeviceDesc[18] = {
    18U,
    0x01U,
    0x00U, 0x02U,
    0x00U,
    0x00U,
    0x00U,
    XFIRE_EP_SIZE,
    static_cast<uint8_t>(XFIRE_VID & 0xFFU),
    static_cast<uint8_t>((XFIRE_VID >> 8) & 0xFFU),
    static_cast<uint8_t>(XFIRE_PID & 0xFFU),
    static_cast<uint8_t>((XFIRE_PID >> 8) & 0xFFU),
    0x00U, 0x01U,
    1U,
    2U,
    3U,
    1U
};

constexpr uint8_t kConfigDesc[kConfigTotalLen] = {
    9U, 0x02U,
    static_cast<uint8_t>(kConfigTotalLen & 0xFFU),
    static_cast<uint8_t>((kConfigTotalLen >> 8) & 0xFFU),
    1U,
    1U,
    0U,
    0x80U,
    50U,

    9U, 0x04U,
    0U,
    0U,
    2U,
    0x03U,
    0x00U,
    0x00U,
    2U,

    9U, 0x21U,
    0x11U, 0x01U,
    0x00U,
    1U,
    0x22U,
    static_cast<uint8_t>(kHidReportDescLen & 0xFFU),
    static_cast<uint8_t>((kHidReportDescLen >> 8) & 0xFFU),

    7U, 0x05U,
    0x81U,
    0x03U,
    XFIRE_EP_SIZE, 0x00U,
    1U,

    7U, 0x05U,
    0x01U,
    0x03U,
    XFIRE_EP_SIZE, 0x00U,
    1U
};

constexpr uint8_t kLangDesc[4] = { 4U, 0x03U, 0x09U, 0x04U };

volatile uint32_t g_tickMs = 0U;
volatile bool     g_usbConfigured = false;
volatile bool     g_hasNewRx = false;
volatile bool     g_txBusy = false;
volatile bool     g_hseReady = false;
volatile uint32_t g_lseElapsedMs = 0U;

// 2 = HSE (25 МГц) не завелся, работа на HSI
// 3 = получен 1-й USB Reset (тактирование по LSE в норме)
// 4 = после USBRST поднят ENUMDNE (bit 13) или OEPINT (bit 19) или RXFLVL
// 5 = вызван handleSetupPacket для SETUP-пакета
// 6 = выполнен SET_CONFIGURATION или обмен по EP1
// 7 = получено >= 2 USB Reset (повторный сброс шины)
// 8 = рассинхрон SysTick и эталонного часового кварца LSE (32.768 кГц)
// 9 = часовой кварц LSE (32.768 кГц) не запустился
volatile uint8_t  g_stage = 3U;
volatile uint32_t g_resetCount = 0U;

uint8_t  g_blinkTarget = 3U;
uint8_t  g_blinkCount  = 0U;
bool     g_blinkLedOn  = false;
bool     g_blinkPause  = false;
uint32_t g_blinkMarkMs = 0U;

uint8_t  g_rxBuf[XFIRE_EP_SIZE] = {0};
uint8_t  g_txBuf[XFIRE_EP_SIZE] = {0};
uint8_t  g_ep0Buf[64] = {0};
uint8_t  g_strBuf[64] = {0};
uint32_t g_pktCounter = 0U;

uint8_t  g_pendingSetAddr = 0U;
bool     g_hasPendingAddr = false;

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

void indicateStageBlocking(uint8_t pulses) {
    for (uint8_t i = 0U; i < pulses; ++i) {
        ledOn();
        delayMs(STEP_INTERVAL_MS);
        ledOff();
        delayMs(STEP_INTERVAL_MS);
    }
    delayMs(STEP_INTERVAL_MS);
}

void updateStageBlinkNonBlocking(uint32_t nowMs) {
    const uint8_t curStage = g_stage;
    if (curStage != g_blinkTarget && !g_blinkLedOn && g_blinkCount == 0U) {
        g_blinkTarget = curStage;
        g_blinkPause = false;
        g_blinkMarkMs = nowMs;
    }

    if (g_blinkPause) {
        if ((nowMs - g_blinkMarkMs) >= SERIES_PAUSE_MS) {
            g_blinkPause = false;
            g_blinkCount = 0U;
            g_blinkTarget = g_stage;
            g_blinkMarkMs = nowMs;
        }
        return;
    }

    if (g_blinkCount >= g_blinkTarget) {
        g_blinkPause = true;
        g_blinkMarkMs = nowMs;
        return;
    }

    if (!g_blinkLedOn) {
        if ((nowMs - g_blinkMarkMs) >= STEP_INTERVAL_MS) {
            ledOn();
            g_blinkLedOn = true;
            g_blinkMarkMs = nowMs;
        }
    } else {
        if ((nowMs - g_blinkMarkMs) >= STEP_INTERVAL_MS) {
            ledOff();
            g_blinkLedOn = false;
            ++g_blinkCount;
            g_blinkMarkMs = nowMs;
        }
    }
}

void ignoreVbusPa9() {
    otgReg(OTG_GOTGCTL_OFF) |= (GOTGCTL_BVALOEN | GOTGCTL_BVALOVAL);
    otgReg(OTG_GCCFG_OFF)  |= GCCFG_PWRDWN;
    otgReg(OTG_GCCFG_OFF)  &= ~GCCFG_VBDEN;
}

void configureClockSafe() {
    rcc()->APB1ENR |= RCC_APB1ENR_PWREN;
    (void)rcc()->APB1ENR;
    pwr()->CR |= PWR_CR_VOS_SCALE1;

    if ((rcc()->CFGR & RCC_CFGR_SWS_MASK) != RCC_CFGR_SWS_HSI) {
        rcc()->CFGR &= ~RCC_CFGR_SW_MASK;
        rcc()->CFGR |= RCC_CFGR_SW_HSI;
        for (uint32_t wait = 0U; wait < 200000U; ++wait) {
            if ((rcc()->CFGR & RCC_CFGR_SWS_MASK) == RCC_CFGR_SWS_HSI) {
                break;
            }
            nopDelay();
        }
    }

    rcc()->CR &= ~RCC_CR_PLLON;
    for (uint32_t wait = 0U; wait < 100000U; ++wait) {
        if ((rcc()->CR & RCC_CR_PLLRDY) == 0U) {
            break;
        }
        nopDelay();
    }

    bool useHse = false;
    rcc()->CR |= RCC_CR_HSEON;
    for (uint32_t wait = 0U; wait < 300000U; ++wait) {
        if ((rcc()->CR & RCC_CR_HSERDY) != 0U) {
            useHse = true;
            break;
        }
        nopDelay();
    }
    g_hseReady = useHse;

    if (useHse) {
        const uint32_t pllm = (HSE_CRYSTAL_MHZ == 8U) ? 8U : 25U;
        rcc()->PLLCFGR = (pllm << RCC_PLLCFGR_PLLM_Pos) |
                         (192U << RCC_PLLCFGR_PLLN_Pos) |
                         (0U << RCC_PLLCFGR_PLLP_Pos) |
                         RCC_PLLCFGR_PLLSRC_HSE |
                         (4U << RCC_PLLCFGR_PLLQ_Pos);
    } else {
        rcc()->PLLCFGR = (16U << RCC_PLLCFGR_PLLM_Pos) |
                         (192U << RCC_PLLCFGR_PLLN_Pos) |
                         (0U << RCC_PLLCFGR_PLLP_Pos) |
                         (4U << RCC_PLLCFGR_PLLQ_Pos);
    }

    flash()->ACR = FLASH_ACR_ICEN | FLASH_ACR_DCEN | FLASH_ACR_PRFTEN | FLASH_ACR_LATENCY_3WS;

    rcc()->CFGR &= ~(RCC_CFGR_HPRE_MASK | RCC_CFGR_PPRE1_MASK | RCC_CFGR_PPRE2_MASK);
    rcc()->CFGR |= (RCC_CFGR_HPRE_DIV1 | RCC_CFGR_PPRE1_DIV2 | RCC_CFGR_PPRE2_DIV1);

    rcc()->CR |= RCC_CR_PLLON;
    bool pllLocked = false;
    for (uint32_t wait = 0U; wait < 300000U; ++wait) {
        if ((rcc()->CR & RCC_CR_PLLRDY) != 0U) {
            pllLocked = true;
            break;
        }
        nopDelay();
    }

    if (!pllLocked) {
        return;
    }

    rcc()->CFGR &= ~RCC_CFGR_SW_MASK;
    rcc()->CFGR |= RCC_CFGR_SW_PLL;
    for (uint32_t wait = 0U; wait < 300000U; ++wait) {
        if ((rcc()->CFGR & RCC_CFGR_SWS_MASK) == RCC_CFGR_SWS_PLL) {
            break;
        }
        nopDelay();
    }
}

uint8_t verifyClockAgainstLse32k() {
    if (!g_hseReady) {
        return 2U;
    }

    pwr()->CR |= PWR_CR_DBP;
    (void)pwr()->CR;

    rcc()->BDCR |= RCC_BDCR_LSEON;
    bool lseOk = false;
    for (uint32_t wait = 0U; wait < 1500000U; ++wait) {
        if ((rcc()->BDCR & RCC_BDCR_LSERDY) != 0U) {
            lseOk = true;
            break;
        }
        nopDelay();
    }

    if (!lseOk) {
        return 9U;
    }

    if ((rcc()->BDCR & RCC_BDCR_RTCEN) == 0U) {
        rcc()->BDCR &= ~(3U << 8);
        rcc()->BDCR |= (RCC_BDCR_RTCSEL_LSE | RCC_BDCR_RTCEN);
    }

    // Снимаем защиту записи RTC и переводим в режим инициализации для 1 Гц от 32.768 кГц
    rtc()->WPR = 0xCAU;
    rtc()->WPR = 0x53U;
    rtc()->ISR |= RTC_ISR_INIT;
    uint32_t initGuard = 0U;
    while ((rtc()->ISR & RTC_ISR_INITF) == 0U && initGuard < 300000U) {
        ++initGuard;
        nopDelay();
    }

    if ((rtc()->ISR & RTC_ISR_INITF) != 0U) {
        // PREDIV_A = 127 (деление на 128), PREDIV_S = 255 (деление на 256) => 32768 / (128 * 256) = 1 Гц
        rtc()->PRER = (127U << 16) | 255U;
        rtc()->ISR &= ~RTC_ISR_INIT;
    }
    rtc()->WPR = 0xFFU;

    const uint32_t startTr = rtc()->TR;
    const uint32_t startTick = getTickMs();
    uint32_t guard = 0U;
    while (rtc()->TR == startTr && guard < 12000000U) {
        ++guard;
        nopDelay();
    }

    if (rtc()->TR == startTr) {
        return 9U;
    }

    const uint32_t elapsedMs = getTickMs() - startTick;
    g_lseElapsedMs = elapsedMs;

    // При корректных 96 МГц за 1 эталонную секунду LSE должно пройти ~1000 мс
    if (elapsedMs < 850U || elapsedMs > 1200U) {
        return 8U;
    }

    return 3U;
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

    gpioC()->MODER &= ~(3U << (LED_PIN_NUM * 2U));
    gpioC()->MODER |=  (1U << (LED_PIN_NUM * 2U));
    gpioC()->OTYPER &= ~LED_PIN_MASK;
    gpioC()->OSPEEDR &= ~(3U << (LED_PIN_NUM * 2U));
    gpioC()->OSPEEDR |=  (1U << (LED_PIN_NUM * 2U));
    gpioC()->PUPDR &= ~(3U << (LED_PIN_NUM * 2U));
    ledOff();

    gpioA()->MODER &= ~(3U << (9U * 2U));
    gpioA()->PUPDR &= ~(3U << (9U * 2U));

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

void writeFifo(uint32_t epNum, const uint8_t* src, uint16_t len) {
    const uint32_t words = (static_cast<uint32_t>(len) + 3U) / 4U;
    for (uint32_t i = 0U; i < words; ++i) {
        uint32_t word = 0U;
        for (uint32_t b = 0U; b < 4U; ++b) {
            const uint32_t idx = i * 4U + b;
            if (idx < len) {
                word |= (static_cast<uint32_t>(src[idx]) << (b * 8U));
            }
        }
        otgFifo(epNum) = word;
    }
}

void readFifoWords(uint8_t* dst, uint16_t len) {
    const uint32_t words = (static_cast<uint32_t>(len) + 3U) / 4U;
    uint32_t pos = 0U;
    for (uint32_t i = 0U; i < words; ++i) {
        const uint32_t word = otgReg(OTG_FIFO0_OFF);
        for (uint32_t b = 0U; b < 4U; ++b) {
            if (pos < len) {
                dst[pos++] = static_cast<uint8_t>((word >> (b * 8U)) & 0xFFU);
            }
        }
    }
}

void flushTxFifo(uint32_t num) {
    otgReg(OTG_GRSTCTL_OFF) = GRSTCTL_TXFFLSH | (num << 6);
    uint32_t guard = 0U;
    while ((otgReg(OTG_GRSTCTL_OFF) & GRSTCTL_TXFFLSH) != 0U && guard < 200000U) {
        ++guard;
        nopDelay();
    }
}

void flushRxFifo() {
    otgReg(OTG_GRSTCTL_OFF) = GRSTCTL_RXFFLSH;
    uint32_t guard = 0U;
    while ((otgReg(OTG_GRSTCTL_OFF) & GRSTCTL_RXFFLSH) != 0U && guard < 200000U) {
        ++guard;
        nopDelay();
    }
}

void armEp0OutSetup() {
    otgReg(OTG_DOEPCTL0_OFF) &= ~DOEPCTL_STALL;
    otgReg(OTG_DOEPTSIZ0_OFF) = (3U << 29) | (1U << 19) | 8U;
    otgReg(OTG_DOEPCTL0_OFF)  = DOEPCTL_EPENA | DOEPCTL_CNAK;
}

void armEp1Out64(bool forceData0) {
    otgReg(OTG_DOEPTSIZ1_OFF) = (1U << 19) | XFIRE_EP_SIZE;
    uint32_t ctl = DOEPCTL_USBAEP | DOEPCTL_EPTYP_INTR |
                   DOEPCTL_CNAK | DOEPCTL_EPENA | XFIRE_EP_SIZE;
    if (forceData0) {
        ctl |= DOEPCTL_SD0PID;
    }
    otgReg(OTG_DOEPCTL1_OFF) = ctl;
}

void sendEp0In(const uint8_t* data, uint16_t len, uint16_t reqLen) {
    const uint16_t total = (len < reqLen) ? len : reqLen;
    if (total > sizeof(g_ep0Buf)) {
        return;
    }
    if (total > 0U) {
        memcpy(g_ep0Buf, data, total);
    }
    otgReg(OTG_DIEPCTL0_OFF) &= ~DIEPCTL_STALL;
    const uint32_t pktCnt = (total == 0U) ? 1U : ((total + 63U) / 64U);
    otgReg(OTG_DIEPTSIZ0_OFF) = (pktCnt << 19) | total;
    otgReg(OTG_DIEPCTL0_OFF)  = DIEPCTL_CNAK | DIEPCTL_EPENA;
    if (total > 0U) {
        writeFifo(0U, g_ep0Buf, total);
    }
}

void sendEp0ZeroStatus() {
    otgReg(OTG_DIEPCTL0_OFF) &= ~DIEPCTL_STALL;
    otgReg(OTG_DIEPTSIZ0_OFF) = (1U << 19) | 0U;
    otgReg(OTG_DIEPCTL0_OFF)  = DIEPCTL_CNAK | DIEPCTL_EPENA;
}

const uint8_t* buildStringDesc(uint8_t index, uint16_t& outLen) {
    if (index == 0U) {
        outLen = sizeof(kLangDesc);
        return kLangDesc;
    }
    const char* s = nullptr;
    if (index == 1U || index == 2U) {
        s = "XFire";
    } else if (index == 3U) {
        s = "XFIRE-F411-01";
    } else {
        return nullptr;
    }

    const size_t n = strlen(s);
    const uint16_t descBytes = static_cast<uint16_t>(2U + 2U * n);
    if (descBytes > sizeof(g_strBuf)) {
        return nullptr;
    }
    g_strBuf[0] = static_cast<uint8_t>(descBytes);
    g_strBuf[1] = 0x03U;
    for (size_t i = 0U; i < n; ++i) {
        g_strBuf[2U + i * 2U] = static_cast<uint8_t>(s[i]);
        g_strBuf[3U + i * 2U] = 0x00U;
    }
    outLen = descBytes;
    return g_strBuf;
}

void handleSetupPacket(const uint8_t setup[8]) {
    const uint8_t  bmRequestType = setup[0];
    const uint8_t  bRequest      = setup[1];
    const uint16_t wValue        = static_cast<uint16_t>(setup[2]) | (static_cast<uint16_t>(setup[3]) << 8);
    const uint16_t wIndex        = static_cast<uint16_t>(setup[4]) | (static_cast<uint16_t>(setup[5]) << 8);
    const uint16_t wLength       = static_cast<uint16_t>(setup[6]) | (static_cast<uint16_t>(setup[7]) << 8);

    (void)wIndex;

    if (g_stage < 5U) {
        g_stage = 5U;
    }

    if (bRequest == 0x05U) {
        g_pendingSetAddr = static_cast<uint8_t>(wValue & 0x7FU);
        g_hasPendingAddr = true;
        sendEp0ZeroStatus();
        return;
    }

    if (bRequest == 0x06U) {
        const uint8_t descType  = static_cast<uint8_t>((wValue >> 8) & 0xFFU);
        const uint8_t descIndex = static_cast<uint8_t>(wValue & 0xFFU);

        if (descType == 0x01U) {
            sendEp0In(kDeviceDesc, sizeof(kDeviceDesc), wLength);
            return;
        }
        if (descType == 0x02U) {
            sendEp0In(kConfigDesc, sizeof(kConfigDesc), wLength);
            return;
        }
        if (descType == 0x03U) {
            uint16_t slen = 0U;
            const uint8_t* sptr = buildStringDesc(descIndex, slen);
            if (sptr != nullptr) {
                sendEp0In(sptr, slen, wLength);
                return;
            }
        }
        if (descType == 0x22U) {
            sendEp0In(kXfireHidReportDesc, kHidReportDescLen, wLength);
            return;
        }
    }

    if (bRequest == 0x09U) {
        g_usbConfigured = (wValue != 0U);
        g_txBusy = false;
        g_stage = g_usbConfigured ? 6U : 5U;
        otgReg(OTG_DIEPCTL1_OFF) = DIEPCTL_USBAEP | DIEPCTL_EPTYP_INTR | DIEPCTL_SD0PID | DIEPCTL_SNAK | XFIRE_EP_SIZE;
        armEp1Out64(true);
        sendEp0ZeroStatus();
        return;
    }

    if ((bmRequestType & 0x60U) == 0x20U && bRequest == 0x0AU) {
        sendEp0ZeroStatus();
        return;
    }

    sendEp0ZeroStatus();
}

void onUsbReset() {
    g_usbConfigured = false;
    g_pendingSetAddr = 0U;
    g_hasPendingAddr = false;
    g_txBusy = false;
    g_hasNewRx = false;

    ++g_resetCount;
    if (g_stage == 3U || g_stage == 7U) {
        g_stage = (g_resetCount >= 2U) ? 7U : 3U;
    }

    otgReg(OTG_GUSBCFG_OFF) |= (GUSBCFG_PHYSEL | GUSBCFG_FDMOD);

    flushTxFifo(16U);
    flushRxFifo();

    otgReg(OTG_DIEPINT0_OFF) = 0xFFU;
    otgReg(OTG_DIEPINT1_OFF) = 0xFFU;
    otgReg(OTG_DOEPINT0_OFF) = 0xFFU;
    otgReg(OTG_DOEPINT1_OFF) = 0xFFU;

    otgReg(OTG_DCFG_OFF) = (otgReg(OTG_DCFG_OFF) & ~((0x7FU << 4) | 3U)) | 3U;
    otgReg(OTG_DIEPCTL0_OFF) &= ~3U;

    otgReg(OTG_GRXFSIZ_OFF)  = 128U;
    otgReg(OTG_DIEPTXF0_OFF) = (32U << 16) | 128U;
    otgReg(OTG_DIEPTXF1_OFF) = (32U << 16) | 160U;

    otgReg(OTG_DAINTMSK_OFF)  = (1U << 0) | (1U << 1) | (1U << 16) | (1U << 17);
    otgReg(OTG_DOEPMSK_OFF)   = DOEPINT_XFRC | DOEPINT_STUP;
    otgReg(OTG_DIEPMSK_OFF)   = DIEPINT_XFRC;

    armEp0OutSetup();
}

void initXfireUsbHid() {
    nvic()->ICER[OTG_FS_IRQ_NUM >> 5U] = (1U << (OTG_FS_IRQ_NUM & 31U));

    rcc()->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
    (void)rcc()->APB2ENR;
    rcc()->AHB2ENR |= RCC_AHB2ENR_OTGFSEN;
    (void)rcc()->AHB2ENR;

    ignoreVbusPa9();

    otgReg(OTG_DCTL_OFF) |= DCTL_SDIS;
    delayMs(10U);

    otgReg(OTG_GRSTCTL_OFF) |= GRSTCTL_CSRST;
    uint32_t rstGuard = 0U;
    while ((otgReg(OTG_GRSTCTL_OFF) & GRSTCTL_CSRST) != 0U && rstGuard < 200000U) {
        ++rstGuard;
        nopDelay();
    }
    delayMs(5U);

    otgReg(OTG_GUSBCFG_OFF) &= ~(GUSBCFG_TOCAL_MASK | (0xFU << 10));
    otgReg(OTG_GUSBCFG_OFF) |= (GUSBCFG_PHYSEL | GUSBCFG_TRDT_16BIT | GUSBCFG_FDMOD);
    delayMs(25U);

    otgReg(OTG_DCFG_OFF) = (otgReg(OTG_DCFG_OFF) & ~3U) | 3U;

    ignoreVbusPa9();

    otgReg(OTG_GINTMSK_OFF) = GINT_USBRST | GINT_ENUMDNE | GINT_RXFLVL |
                              GINT_IEPINT | GINT_OEPINT | GINT_USBSUSP | GINT_WKUPIINT;
    otgReg(OTG_GAHBCFG_OFF) |= (GAHBCFG_GINTMSK | GAHBCFG_TXFELVL);

    otgReg(OTG_DCTL_OFF) &= ~DCTL_SDIS;
}

void sendXfireInPacket(const uint8_t pkt[XFIRE_EP_SIZE]) {
    if (!g_usbConfigured || g_txBusy) {
        return;
    }
    g_txBusy = true;
    otgReg(OTG_DIEPTSIZ1_OFF) = (1U << 19) | XFIRE_EP_SIZE;
    otgReg(OTG_DIEPCTL1_OFF)  = DIEPCTL_USBAEP | DIEPCTL_EPTYP_INTR |
                                 DIEPCTL_CNAK | DIEPCTL_EPENA | XFIRE_EP_SIZE;
    writeFifo(1U, pkt, XFIRE_EP_SIZE);
}

void buildResponsePacket(const uint8_t inData[XFIRE_EP_SIZE], uint8_t outData[XFIRE_EP_SIZE]) {
    memset(outData, 0, XFIRE_EP_SIZE);
    outData[0] = static_cast<uint8_t>('X');
    outData[1] = static_cast<uint8_t>('F');
    outData[2] = static_cast<uint8_t>((g_pktCounter >> 24) & 0xFFU);
    outData[3] = static_cast<uint8_t>((g_pktCounter >> 16) & 0xFFU);
    outData[4] = static_cast<uint8_t>((g_pktCounter >> 8) & 0xFFU);
    outData[5] = static_cast<uint8_t>(g_pktCounter & 0xFFU);

    for (size_t i = 6U; i < XFIRE_EP_SIZE; ++i) {
        outData[i] = static_cast<uint8_t>(inData[i] ^ 0xA5U);
    }
    ++g_pktCounter;
}

void pollUsbEventsUnlocked() {
    ignoreVbusPa9();

    uint32_t gintsts = otgReg(OTG_GINTSTS_OFF);

    if ((gintsts & GINT_USBRST) != 0U) {
        otgReg(OTG_GINTSTS_OFF) = GINT_USBRST;
        onUsbReset();
    }

    gintsts = otgReg(OTG_GINTSTS_OFF);
    if ((gintsts & GINT_ENUMDNE) != 0U) {
        otgReg(OTG_GINTSTS_OFF) = GINT_ENUMDNE;
        otgReg(OTG_DIEPCTL0_OFF) &= ~3U;
        armEp0OutSetup();
        if (g_stage < 4U) {
            g_stage = 4U;
        }
    }

    uint32_t rxGuard = 0U;
    while ((otgReg(OTG_GINTSTS_OFF) & GINT_RXFLVL) != 0U && rxGuard < 32U) {
        ++rxGuard;
        if (g_stage < 4U) {
            g_stage = 4U;
        }
        const uint32_t rxstsp = otgReg(OTG_GRXSTSP_OFF);
        const uint32_t epnum  = rxstsp & 0xFU;
        const uint16_t bcnt   = static_cast<uint16_t>((rxstsp >> 4) & 0x7FFU);
        const uint32_t pktsts = (rxstsp >> 17) & 0xFU;

        if (pktsts == 0x6U && epnum == 0U && bcnt == 8U) {
            uint8_t setupBuf[8] = {0};
            readFifoWords(setupBuf, 8U);
            handleSetupPacket(setupBuf);
        } else if (pktsts == 0x2U && bcnt > 0U) {
            if (epnum == 1U) {
                const uint16_t n = (bcnt < XFIRE_EP_SIZE) ? bcnt : XFIRE_EP_SIZE;
                memset(g_rxBuf, 0, XFIRE_EP_SIZE);
                readFifoWords(g_rxBuf, n);
                g_hasNewRx = true;
            } else {
                uint8_t dummy[64];
                readFifoWords(dummy, (bcnt < sizeof(dummy)) ? bcnt : sizeof(dummy));
            }
        }
    }

    gintsts = otgReg(OTG_GINTSTS_OFF);
    if ((gintsts & GINT_IEPINT) != 0U) {
        if (g_stage < 4U) {
            g_stage = 4U;
        }
        const uint32_t daint = otgReg(OTG_DAINT_OFF);
        if ((daint & (1U << 0)) != 0U) {
            const uint32_t ep0int = otgReg(OTG_DIEPINT0_OFF);
            otgReg(OTG_DIEPINT0_OFF) = ep0int;
            if ((ep0int & DIEPINT_XFRC) != 0U) {
                if (g_hasPendingAddr) {
                    g_hasPendingAddr = false;
                    otgReg(OTG_DCFG_OFF) &= ~(0x7FU << 4);
                    otgReg(OTG_DCFG_OFF) |= (static_cast<uint32_t>(g_pendingSetAddr) << 4);
                }
                armEp0OutSetup();
            }
        }
        if ((daint & (1U << 1)) != 0U) {
            const uint32_t ep1int = otgReg(OTG_DIEPINT1_OFF);
            otgReg(OTG_DIEPINT1_OFF) = ep1int;
            if ((ep1int & DIEPINT_XFRC) != 0U) {
                g_txBusy = false;
            }
        }
    }

    gintsts = otgReg(OTG_GINTSTS_OFF);
    if ((gintsts & GINT_OEPINT) != 0U) {
        if (g_stage < 4U) {
            g_stage = 4U;
        }
        const uint32_t daint = otgReg(OTG_DAINT_OFF);
        if ((daint & (1U << 16)) != 0U) {
            const uint32_t doep0 = otgReg(OTG_DOEPINT0_OFF);
            otgReg(OTG_DOEPINT0_OFF) = doep0;
            if ((doep0 & DOEPINT_STUP) != 0U) {
                armEp0OutSetup();
            }
        }
        if ((daint & (1U << 17)) != 0U) {
            const uint32_t doep1 = otgReg(OTG_DOEPINT1_OFF);
            otgReg(OTG_DOEPINT1_OFF) = doep1;
            if ((doep1 & DOEPINT_XFRC) != 0U) {
                armEp1Out64(false);
            }
        }
    }

    gintsts = otgReg(OTG_GINTSTS_OFF);
    if ((gintsts & (GINT_USBSUSP | GINT_WKUPIINT)) != 0U) {
        otgReg(OTG_GINTSTS_OFF) = (gintsts & (GINT_USBSUSP | GINT_WKUPIINT));
    }
}

void pollUsbEvents() {
    const uint32_t primask = enterCritical();
    pollUsbEventsUnlocked();
    exitCritical(primask);
}

} // namespace

extern "C" void Default_Handler(void) {
    rcc()->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;
    gpioC()->MODER &= ~(3U << (LED_PIN_NUM * 2U));
    gpioC()->MODER |=  (1U << (LED_PIN_NUM * 2U));
    while (true) {
        ledOn();
        for (volatile uint32_t i = 0U; i < 600000U; ++i) {
            nopDelay();
        }
        ledOff();
        for (volatile uint32_t i = 0U; i < 600000U; ++i) {
            nopDelay();
        }
    }
}

extern "C" __attribute__((naked, noreturn)) void Reset_Handler(void) {
    __asm volatile(
        ".syntax unified\n"
        ".thumb\n"
        "ldr sp, =_estack\n"
        "ldr r0, =_sdata\n"
        "ldr r1, =_edata\n"
        "ldr r2, =_sidata\n"
        "1:\n"
        "cmp r0, r1\n"
        "bcs 2f\n"
        "ldr r3, [r2], #4\n"
        "str r3, [r0], #4\n"
        "b 1b\n"
        "2:\n"
        "ldr r0, =_sbss\n"
        "ldr r1, =_ebss\n"
        "movs r2, #0\n"
        "3:\n"
        "cmp r0, r1\n"
        "bcs 4f\n"
        "str r2, [r0], #4\n"
        "b 3b\n"
        "4:\n"
        "bl SystemInit\n"
        "bl main\n"
        "5:\n"
        "b 5b\n"
    );
}

extern "C" void SystemInit(void) {
    *reinterpret_cast<volatile uint32_t*>(SCB_VTOR_ADDR) = 0x08000000UL;

    volatile uint32_t* const cpacr = reinterpret_cast<volatile uint32_t*>(0xE000ED88UL);
    *cpacr |= ((3U << (10U * 2U)) | (3U << (11U * 2U)));
    __asm volatile("dsb");
    __asm volatile("isb");

    configureClockSafe();
}

extern "C" void SysTick_Handler(void) {
    ++g_tickMs;
}

extern "C" void OTG_FS_IRQHandler(void) {
}

using IsrHandlerFn = void (*)(void);

extern "C" __attribute__((section(".isr_vector"), aligned(4), used))
const IsrHandlerFn g_vectorTable[102] = {
    reinterpret_cast<IsrHandlerFn>(&_estack),
    Reset_Handler,
    NMI_Handler,
    HardFault_Handler,
    MemManage_Handler,
    BusFault_Handler,
    UsageFault_Handler,
    nullptr, nullptr, nullptr, nullptr,
    SVC_Handler,
    DebugMon_Handler,
    nullptr,
    PendSV_Handler,
    SysTick_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler,
    OTG_FS_IRQHandler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler
};

int main(void) {
    configureSysTick96Mhz();
    configureGpio();
    indicateStageBlocking(1U);

    const uint8_t clkStage = verifyClockAgainstLse32k();
    g_stage = clkStage;

    initXfireUsbHid();

    const uint32_t t0 = getTickMs();
    g_blinkTarget = g_stage;
    g_blinkCount  = 0U;
    g_blinkLedOn  = false;
    g_blinkPause  = false;
    g_blinkMarkMs = t0;

    while (true) {
        pollUsbEvents();
        updateStageBlinkNonBlocking(getTickMs());

        if (g_hasNewRx) {
            const uint32_t primask = enterCritical();
            uint8_t localRx[XFIRE_EP_SIZE];
            memcpy(localRx, g_rxBuf, XFIRE_EP_SIZE);
            g_hasNewRx = false;
            exitCritical(primask);

            buildResponsePacket(localRx, g_txBuf);
            sendXfireInPacket(g_txBuf);
            g_stage = 6U;
        }
    }
}
