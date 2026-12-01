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
    void HardFault_Handler(void);

    void NMI_Handler(void)            __attribute__((weak, alias("Default_Handler")));
    void MemManage_Handler(void)      __attribute__((weak, alias("Default_Handler")));
    void BusFault_Handler(void)       __attribute__((weak, alias("Default_Handler")));
    void UsageFault_Handler(void)     __attribute__((weak, alias("Default_Handler")));
    void SVC_Handler(void)            __attribute__((weak, alias("Default_Handler")));
    void DebugMon_Handler(void)       __attribute__((weak, alias("Default_Handler")));
    void PendSV_Handler(void)         __attribute__((weak, alias("Default_Handler")));
    void SysTick_Handler(void);
    void OTG_FS_WKUP_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
    void OTG_FS_IRQHandler(void);
}

int main(void);

namespace {

// Стандартный кварц на Black Pill STM32F411: 25 МГц
constexpr uint32_t HSE_CLOCK_HZ       = 25000000UL;
constexpr uint32_t HSI_CLOCK_HZ       = 16000000UL;
constexpr uint32_t PLL_SYSCLK_HZ      = 48000000UL;
constexpr uint32_t USB_TARGET_HZ      = 48000000UL;
constexpr uint32_t VCO_TARGET_HZ      = 192000000UL;

// Включите true только если PA9 на вашей плате физически подключен к VBUS
constexpr bool     ENABLE_PA9_VBUS_SENSE = false;

constexpr uint32_t HSI_READY_TIMEOUT  = 1000000UL;
constexpr uint32_t HSE_READY_TIMEOUT  = 15000000UL;
constexpr uint32_t PLL_READY_TIMEOUT  = 10000000UL;
constexpr uint32_t SW_PLL_TIMEOUT     = 2000000UL;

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
constexpr uint32_t USB_OTG_FS_BASE    = AHB2PERIPH_BASE + 0x0000UL;
constexpr uint32_t DBGMCU_BASE_ADDR   = 0xE0042000UL;

constexpr uint32_t SCS_BASE_ADDR      = 0xE000E000UL;
constexpr uint32_t SCB_VTOR_ADDR      = SCS_BASE_ADDR + 0x0D08UL;
constexpr uint32_t SYSTICK_BASE_ADDR  = SCS_BASE_ADDR + 0x0010UL;
constexpr uint32_t NVIC_BASE_ADDR     = SCS_BASE_ADDR + 0x0100UL;

constexpr uint32_t OTG_FS_WKUP_IRQ_NUM = 42U;
constexpr uint32_t OTG_FS_IRQ_NUM      = 67U;
constexpr uint32_t VECTOR_TABLE_WORDS  = 16U + 86U;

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

constexpr uint32_t GINT_SOF           = (1U << 3);
constexpr uint32_t GINT_RXFLVL        = (1U << 4);
constexpr uint32_t GINT_USBSUSP       = (1U << 11);
constexpr uint32_t GINT_USBRST        = (1U << 12);
constexpr uint32_t GINT_ENUMDNE       = (1U << 13);
constexpr uint32_t GINT_IEPINT        = (1U << 18);
constexpr uint32_t GINT_OEPINT        = (1U << 19);
constexpr uint32_t GINT_WKUPIINT      = (1U << 31);

constexpr uint32_t GCCFG_PWRDWN       = (1U << 16);
constexpr uint32_t GCCFG_VBUSASEN     = (1U << 18);
constexpr uint32_t GCCFG_VBUSBSEN     = (1U << 19);
constexpr uint32_t GCCFG_NOVBUSSENS   = (1U << 21);

constexpr uint32_t DCTL_SDIS          = (1U << 1);

constexpr uint32_t DIEPCTL_MPS0_64    = (0U << 0);
constexpr uint32_t DIEPCTL_USBAEP     = (1U << 15);
constexpr uint32_t DIEPCTL_EPTYP_INTR = (3U << 18);
constexpr uint32_t DIEPCTL_STALL      = (1U << 21);
constexpr uint32_t DIEPCTL_CNAK       = (1U << 26);
constexpr uint32_t DIEPCTL_SNAK       = (1U << 27);
constexpr uint32_t DIEPCTL_SD0PID     = (1U << 28);
constexpr uint32_t DIEPCTL_EPENA      = (1U << 31);

constexpr uint32_t DOEPCTL_USBAEP     = (1U << 15);
constexpr uint32_t DOEPCTL_EPTYP_INTR = (3U << 18);
constexpr uint32_t DOEPCTL_STALL      = (1U << 21);
constexpr uint32_t DOEPCTL_CNAK       = (1U << 26);
constexpr uint32_t DOEPCTL_SD0PID     = (1U << 28);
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
};

struct PwrReg {
    volatile uint32_t CR;
    volatile uint32_t CSR;
};

struct FlashReg {
    volatile uint32_t ACR;
};

struct DbgMcuReg {
    volatile uint32_t IDCODE;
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
inline DbgMcuReg*  dbgMcu()  { return reinterpret_cast<DbgMcuReg*>(DBGMCU_BASE_ADDR); }
inline SysTickReg* sysTick() { return reinterpret_cast<SysTickReg*>(SYSTICK_BASE_ADDR); }
inline NvicReg*    nvic()    { return reinterpret_cast<NvicReg*>(NVIC_BASE_ADDR); }

inline volatile uint32_t& otgReg(uint32_t offset) {
    return *reinterpret_cast<volatile uint32_t*>(USB_OTG_FS_BASE + offset);
}

inline volatile uint32_t& otgFifo(uint32_t epNum) {
    const uint32_t base = USB_OTG_FS_BASE + ((epNum == 0U) ? OTG_FIFO0_OFF : OTG_FIFO1_OFF);
    return *reinterpret_cast<volatile uint32_t*>(base);
}

constexpr uint32_t RCC_CR_HSION           = (1U << 0);
constexpr uint32_t RCC_CR_HSIRDY          = (1U << 1);
constexpr uint32_t RCC_CR_HSEON           = (1U << 16);
constexpr uint32_t RCC_CR_HSERDY          = (1U << 17);
constexpr uint32_t RCC_CR_HSEBYP          = (1U << 18);
constexpr uint32_t RCC_CR_CSSON           = (1U << 19);
constexpr uint32_t RCC_CR_PLLON           = (1U << 24);
constexpr uint32_t RCC_CR_PLLRDY          = (1U << 25);

constexpr uint32_t RCC_PLLCFGR_PLLM_Pos   = 0U;
constexpr uint32_t RCC_PLLCFGR_PLLN_Pos   = 6U;
constexpr uint32_t RCC_PLLCFGR_PLLP_Pos   = 16U;
constexpr uint32_t RCC_PLLCFGR_PLLQ_Pos   = 24U;
constexpr uint32_t RCC_PLLCFGR_PLLSRC_HSI = (0U << 22);
constexpr uint32_t RCC_PLLCFGR_PLLSRC_HSE = (1U << 22);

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

constexpr uint32_t RCC_CIR_CLEAR_ALL      = 0x009F0000UL;

constexpr uint32_t RCC_AHB1ENR_GPIOAEN    = (1U << 0);
constexpr uint32_t RCC_AHB1ENR_GPIOCEN    = (1U << 2);
constexpr uint32_t RCC_AHB2RSTR_OTGFSRST  = (1U << 7);
constexpr uint32_t RCC_AHB2ENR_OTGFSEN    = (1U << 7);
constexpr uint32_t RCC_APB1ENR_PWREN      = (1U << 28);
constexpr uint32_t RCC_APB2ENR_SYSCFGEN   = (1U << 14);
constexpr uint32_t RCC_APB2ENR_DBGMCUEN = (1U << 22);

constexpr uint32_t PWR_CR_VOS_MASK        = (3U << 14);
constexpr uint32_t PWR_CR_VOS_SCALE1      = (3U << 14);

constexpr uint32_t FLASH_ACR_LATENCY_MASK = (0xFU << 0);
constexpr uint32_t FLASH_ACR_LATENCY_0WS  = (0U << 0);
constexpr uint32_t FLASH_ACR_LATENCY_1WS  = (1U << 0);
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

// Все длительности и паузы индикации строго не короче 500 мс
constexpr uint32_t STAGE_PULSE_MS       = 500U;
constexpr uint32_t STAGE_GAP_MS         = 500U;
constexpr uint32_t STAGE_CYCLE_PAUSE_MS = 1500U;
constexpr uint32_t SOF_PULSE_MS         = 500U;
constexpr uint32_t SOF_GAP_MS           = 500U;
constexpr uint32_t SOF_MIN_INTERVAL_MS  = 2500U;
constexpr uint32_t SOF_TIMEOUT_MS       = 500U;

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
volatile uint32_t g_sysClkHz = HSI_CLOCK_HZ;
volatile uint32_t g_usbClkHz = 0U;
volatile bool     g_pll48Locked = false;
volatile uint32_t g_pllWaitCycles = 0U;
volatile uint8_t  g_clockFailReason = 0U; // 0 = ОК, 1 = нет HSERDY, 2 = нет PLLRDY, 3 = нет SWS_PLL

volatile uint32_t g_sofCount = 0U;
volatile uint32_t g_lastSofMs = 0U;
volatile uint32_t g_sofLossCount = 0U;
volatile bool     g_sofActive = false;
volatile bool     g_sofEverSeen = false;
volatile bool     g_sofMarkRequested = false;

volatile uint32_t g_mcuIdcode = 0U;
volatile uint16_t g_mcuDevId = 0U;
volatile uint16_t g_mcuRevId = 0U;
volatile char     g_mcuRevChar = '?';

volatile bool     g_usbConfigured = false;
volatile bool     g_hasNewRx = false;
volatile bool     g_txBusy = false;
volatile bool     g_hasPendingTx = false;

// Коды стадий/диагностики (число импульсов):
// 2 = нет HSERDY (кварц 25 МГц не стартовал), 3 = HSE -> 48MHz ОК, 4 = SOF идет,
// 5 = SETUP/DATA, 6 = CONFIGURED, 7 = HSE ОК, но не залочился PLL,
// 8 = ошибка инициализации OTG_FS, 9 = потеря SOF
volatile uint8_t  g_stage = 2U;
volatile uint32_t g_resetCount = 0U;

enum class BlinkPhase : uint8_t {
    StageOn,
    StageOff,
    StagePause,
    SofOn,
    SofOff
};

BlinkPhase g_blinkPhase      = BlinkPhase::StagePause;
uint8_t    g_blinkTarget     = 2U;
uint8_t    g_blinkDonePulses = 0U;
uint32_t   g_blinkMarkMs     = 0U;
uint32_t   g_lastSofMarkMs   = 0U;

uint8_t  g_rxBuf[XFIRE_EP_SIZE] = {0};
uint8_t  g_txBuf[XFIRE_EP_SIZE] = {0};
uint8_t  g_ep0OutBuf[XFIRE_EP_SIZE] = {0};
uint8_t  g_strBuf[64] = {0};
volatile uint32_t g_pktCounter = 0U;

volatile uint8_t  g_pendingSetAddr = 0U;
volatile bool     g_hasPendingAddr = false;
volatile bool     g_ep0StatusThenSetup = false;

const uint8_t*          g_ep0TxPtr = nullptr;
volatile uint16_t       g_ep0TxRemaining = 0U;
volatile bool           g_ep0TxNeedsZeroZlp = false;
volatile bool           g_ep0ExpectOutData = false;

struct PllConfig {
    uint32_t m;
    uint32_t n;
    uint32_t pReg;
    uint32_t q;
    bool     valid;
};

constexpr PllConfig computeHsePll48(uint32_t hseHz) {
    for (uint32_t m = 2U; m <= 63U; ++m) {
        if ((hseHz % m) != 0U) {
            continue;
        }
        const uint32_t vcoIn = hseHz / m;
        if (vcoIn < 1000000UL || vcoIn > 2000000UL) {
            continue;
        }
        if ((VCO_TARGET_HZ % vcoIn) != 0U) {
            continue;
        }
        const uint32_t n = VCO_TARGET_HZ / vcoIn;
        if (n < 50U || n > 432U) {
            continue;
        }
        constexpr uint32_t q = VCO_TARGET_HZ / USB_TARGET_HZ;
        constexpr uint32_t pDiv = VCO_TARGET_HZ / PLL_SYSCLK_HZ;
        static_assert(q >= 2U && q <= 15U, "Invalid PLLQ");
        static_assert(pDiv == 2U || pDiv == 4U || pDiv == 6U || pDiv == 8U, "Invalid PLLP");
        const uint32_t pReg = (pDiv / 2U) - 1U;
        return PllConfig{m, n, pReg, q, true};
    }
    return PllConfig{0U, 0U, 0U, 0U, false};
}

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

inline void spinNops(uint32_t count) {
    for (volatile uint32_t i = 0U; i < count; ++i) {
        nopDelay();
    }
}

inline void delay15msHsi() {
    // На HSI 16 МГц ~60 000 итераций дают ~15-20 мс до SysTick
    for (volatile uint32_t i = 0U; i < 60000UL; ++i) {
        nopDelay();
    }
}

inline void ledOn() {
    gpioC()->BSRR = (LED_PIN_MASK << 16U);
}

inline void ledOff() {
    gpioC()->BSRR = LED_PIN_MASK;
}

uint32_t getTickMs() {
    const uint32_t primask = enterCritical();
    const uint32_t now = g_tickMs;
    exitCritical(primask);
    return now;
}

void delayMs(uint32_t ms) {
    const uint32_t start = getTickMs();
    while ((getTickMs() - start) < ms) {
        nopDelay();
    }
}

char decodeRevisionLetter(uint16_t revId) {
    switch (revId) {
        case 0x1000U: return 'A';
        case 0x1001U: return 'Z';
        case 0x1003U: return '1';
        case 0x1007U: return '2';
        case 0x1008U: return '3';
        case 0x1010U: return '4';
        case 0x1018U: return '5';
        case 0x2000U: return 'B';
        default:      return 'X';
    }
}

void readMcuRevisionInfo() {
    rcc()->APB2ENR |= RCC_APB2ENR_DBGMCUEN;
    (void)rcc()->APB2ENR;

    const uint32_t idcode = dbgMcu()->IDCODE;
    const uint16_t devId  = static_cast<uint16_t>(idcode & 0x0FFFU);
    const uint16_t revId  = static_cast<uint16_t>((idcode >> 16) & 0xFFFFU);

    g_mcuIdcode  = idcode;
    g_mcuDevId   = devId;
    g_mcuRevId   = revId;
    g_mcuRevChar = decodeRevisionLetter(revId);
}

void indicateStageBlocking(uint8_t pulses) {
    for (uint8_t i = 0U; i < pulses; ++i) {
        ledOn();
        delayMs(STAGE_PULSE_MS);
        ledOff();
        delayMs(STAGE_GAP_MS);
    }
    delayMs(STAGE_CYCLE_PAUSE_MS);
}

void updateOrderedBlink(uint32_t nowMs) {
    uint8_t curStage = 0U;
    bool sofMarkReq = false;
    {
        const uint32_t primask = enterCritical();
        if (g_sofActive && ((nowMs - g_lastSofMs) > SOF_TIMEOUT_MS)) {
            g_sofActive = false;
            ++g_sofLossCount;
            if (!g_usbConfigured && g_stage != 8U && g_stage != 7U) {
                if (g_sofEverSeen && g_stage == 4U) {
                    g_stage = 9U;
                } else if (g_pll48Locked && g_stage != 9U) {
                    g_stage = 3U;
                }
            }
        }
        curStage = g_stage;
        sofMarkReq = g_sofMarkRequested;
        exitCritical(primask);
    }

    switch (g_blinkPhase) {
        case BlinkPhase::StageOn: {
            if ((nowMs - g_blinkMarkMs) >= STAGE_PULSE_MS) {
                ledOff();
                ++g_blinkDonePulses;
                g_blinkMarkMs = nowMs;
                g_blinkPhase = (g_blinkDonePulses < g_blinkTarget)
                                   ? BlinkPhase::StageOff
                                   : BlinkPhase::StagePause;
            }
            break;
        }

        case BlinkPhase::StageOff: {
            if ((nowMs - g_blinkMarkMs) >= STAGE_GAP_MS) {
                ledOn();
                g_blinkMarkMs = nowMs;
                g_blinkPhase  = BlinkPhase::StageOn;
            }
            break;
        }

        case BlinkPhase::StagePause: {
            if ((nowMs - g_blinkMarkMs) >= STAGE_CYCLE_PAUSE_MS) {
                if (sofMarkReq && ((nowMs - g_lastSofMarkMs) >= SOF_MIN_INTERVAL_MS)) {
                    const uint32_t primask = enterCritical();
                    g_sofMarkRequested = false;
                    exitCritical(primask);

                    g_lastSofMarkMs = nowMs;
                    g_blinkMarkMs   = nowMs;
                    g_blinkPhase    = BlinkPhase::SofOn;
                    ledOn();
                } else {
                    g_blinkTarget     = curStage;
                    g_blinkDonePulses = 0U;
                    g_blinkMarkMs     = nowMs;
                    g_blinkPhase      = BlinkPhase::StageOn;
                    ledOn();
                }
            }
            break;
        }

        case BlinkPhase::SofOn: {
            if ((nowMs - g_blinkMarkMs) >= SOF_PULSE_MS) {
                ledOff();
                g_blinkMarkMs = nowMs;
                g_blinkPhase  = BlinkPhase::SofOff;
            }
            break;
        }

        case BlinkPhase::SofOff: {
            if ((nowMs - g_blinkMarkMs) >= SOF_GAP_MS) {
                g_blinkTarget     = curStage;
                g_blinkDonePulses = 0U;
                g_blinkMarkMs     = nowMs;
                g_blinkPhase      = BlinkPhase::StageOn;
                ledOn();
            }
            break;
        }
    }
}

// На STM32F411 подтяжка D+ встроена в ядро USB_OTG_FS (управляется DCTL_SDIS / GCCFG_PWRDWN),
// отдельного GPIO-транзистора подтяжки на плате Black Pill нет.
// PA9 настраивается на VBUS sensing только при ENABLE_PA9_VBUS_SENSE == true.
void applyUsbPhyPowerAndVbus() {
    uint32_t gccfg = otgReg(OTG_GCCFG_OFF);
    gccfg &= ~(GCCFG_VBUSASEN | GCCFG_VBUSBSEN | GCCFG_NOVBUSSENS);
    gccfg |= GCCFG_PWRDWN;

    if constexpr (ENABLE_PA9_VBUS_SENSE) {
        gccfg |= GCCFG_VBUSBSEN;
        otgReg(OTG_GCCFG_OFF) = gccfg;
        otgReg(OTG_GOTGCTL_OFF) &= ~(GOTGCTL_BVALOEN | GOTGCTL_BVALOVAL);
    } else {
        gccfg |= GCCFG_NOVBUSSENS;
        otgReg(OTG_GCCFG_OFF) = gccfg;
        otgReg(OTG_GOTGCTL_OFF) |= (GOTGCTL_BVALOEN | GOTGCTL_BVALOVAL);
    }
}

bool startHsePll48() {
    g_pll48Locked = false;
    g_usbClkHz = 0U;
    g_pllWaitCycles = 0U;
    g_clockFailReason = 0U;

    rcc()->CIR = RCC_CIR_CLEAR_ALL;
    rcc()->CIR = 0U;

    constexpr PllConfig pllCfg = computeHsePll48(HSE_CLOCK_HZ);
    static_assert(pllCfg.valid, "Cannot compute valid PLL48 settings for HSE_CLOCK_HZ");

    rcc()->CR |= RCC_CR_HSION;
    for (uint32_t wait = 0U; wait < HSI_READY_TIMEOUT; ++wait) {
        if ((rcc()->CR & RCC_CR_HSIRDY) != 0U) {
            break;
        }
        nopDelay();
    }

    rcc()->CFGR = (rcc()->CFGR & ~RCC_CFGR_SW_MASK) | RCC_CFGR_SW_HSI;
    for (uint32_t wait = 0U; wait < 1000000U; ++wait) {
        if ((rcc()->CFGR & RCC_CFGR_SWS_MASK) == RCC_CFGR_SWS_HSI) {
            break;
        }
        nopDelay();
    }

    rcc()->CR &= ~(RCC_CR_PLLON | RCC_CR_CSSON);
    for (uint32_t wait = 0U; wait < 1000000U; ++wait) {
        if ((rcc()->CR & RCC_CR_PLLRDY) == 0U) {
            break;
        }
        nopDelay();
    }

    rcc()->CR &= ~(RCC_CR_HSEON | RCC_CR_HSEBYP);
    for (uint32_t wait = 0U; wait < 1000000U; ++wait) {
        if ((rcc()->CR & RCC_CR_HSERDY) == 0U) {
            break;
        }
        nopDelay();
    }
    __asm volatile("dsb" : : : "memory");

    rcc()->CR |= RCC_CR_HSEON;
    __asm volatile("dsb" : : : "memory");
    delay15msHsi();

    bool hseReady = false;
    for (uint32_t wait = 0U; wait < HSE_READY_TIMEOUT; ++wait) {
        if ((rcc()->CR & RCC_CR_HSERDY) != 0U) {
            hseReady = true;
            break;
        }
        nopDelay();
    }

    if (!hseReady) {
        rcc()->CR &= ~RCC_CR_HSEON;
        g_sysClkHz = HSI_CLOCK_HZ;
        g_clockFailReason = 1U;
        return false;
    }

    rcc()->APB1ENR |= RCC_APB1ENR_PWREN;
    (void)rcc()->APB1ENR;
    pwr()->CR = (pwr()->CR & ~PWR_CR_VOS_MASK) | PWR_CR_VOS_SCALE1;

    flash()->ACR = FLASH_ACR_ICEN | FLASH_ACR_DCEN | FLASH_ACR_PRFTEN | FLASH_ACR_LATENCY_1WS;
    rcc()->CFGR &= ~(RCC_CFGR_HPRE_MASK | RCC_CFGR_PPRE1_MASK | RCC_CFGR_PPRE2_MASK);
    rcc()->CFGR |= (RCC_CFGR_HPRE_DIV1 | RCC_CFGR_PPRE1_DIV2 | RCC_CFGR_PPRE2_DIV1);

    rcc()->PLLCFGR = RCC_PLLCFGR_PLLSRC_HSE |
                     (pllCfg.m << RCC_PLLCFGR_PLLM_Pos) |
                     (pllCfg.n << RCC_PLLCFGR_PLLN_Pos) |
                     (pllCfg.pReg << RCC_PLLCFGR_PLLP_Pos) |
                     (pllCfg.q << RCC_PLLCFGR_PLLQ_Pos);
    __asm volatile("dsb" : : : "memory");

    rcc()->CR |= RCC_CR_PLLON;
    bool pllLocked = false;
    for (uint32_t wait = 0U; wait < PLL_READY_TIMEOUT; ++wait) {
        ++g_pllWaitCycles;
        if ((rcc()->CR & RCC_CR_PLLRDY) != 0U) {
            pllLocked = true;
            break;
        }
        nopDelay();
    }

    if (!pllLocked) {
        rcc()->CR &= ~RCC_CR_PLLON;
        flash()->ACR = (flash()->ACR & ~FLASH_ACR_LATENCY_MASK) | FLASH_ACR_LATENCY_0WS;
        rcc()->CFGR &= ~(RCC_CFGR_HPRE_MASK | RCC_CFGR_PPRE1_MASK | RCC_CFGR_PPRE2_MASK);
        g_sysClkHz = HSI_CLOCK_HZ;
        g_clockFailReason = 2U;
        rcc()->CIR = RCC_CIR_CLEAR_ALL;
        return false;
    }

    rcc()->CFGR = (rcc()->CFGR & ~RCC_CFGR_SW_MASK) | RCC_CFGR_SW_PLL;
    bool swOk = false;
    for (uint32_t wait = 0U; wait < SW_PLL_TIMEOUT; ++wait) {
        if ((rcc()->CFGR & RCC_CFGR_SWS_MASK) == RCC_CFGR_SWS_PLL) {
            swOk = true;
            break;
        }
        nopDelay();
    }

    rcc()->CIR = RCC_CIR_CLEAR_ALL;

    if (!swOk) {
        g_sysClkHz = HSI_CLOCK_HZ;
        g_clockFailReason = 3U;
        return false;
    }

    const uint32_t pllcfgr = rcc()->PLLCFGR;
    const bool srcIsHse = ((pllcfgr & RCC_PLLCFGR_PLLSRC_HSE) != 0U);
    const uint32_t m = (pllcfgr >> RCC_PLLCFGR_PLLM_Pos) & 0x3FU;
    const uint32_t n = (pllcfgr >> RCC_PLLCFGR_PLLN_Pos) & 0x1FFU;
    const uint32_t pReg = (pllcfgr >> RCC_PLLCFGR_PLLP_Pos) & 0x3U;
    const uint32_t q = (pllcfgr >> RCC_PLLCFGR_PLLQ_Pos) & 0xFU;
    const uint32_t pDiv = (pReg + 1U) * 2U;

    if (!srcIsHse || m == 0U || pDiv == 0U || q == 0U) {
        g_sysClkHz = HSI_CLOCK_HZ;
        g_clockFailReason = 2U;
        return false;
    }

    const uint32_t vcoHz = (HSE_CLOCK_HZ / m) * n;
    const uint32_t sysHz = vcoHz / pDiv;
    const uint32_t usbHz = vcoHz / q;

    g_sysClkHz = sysHz;
    g_usbClkHz = usbHz;
    g_pll48Locked = (sysHz == PLL_SYSCLK_HZ) && (usbHz == USB_TARGET_HZ);

    if (!g_pll48Locked) {
        g_clockFailReason = 2U;
    }
    return g_pll48Locked;
}

void configureSysTick() {
    const uint32_t reload = (g_sysClkHz / 1000U) - 1U;
    sysTick()->CTRL = 0U;
    sysTick()->LOAD = reload;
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

    // PA9 (VBUS): вход без подтяжки (используется как OTG_FS_VBUS при ENABLE_PA9_VBUS_SENSE)
    gpioA()->MODER &= ~(3U << (9U * 2U));
    gpioA()->OTYPER &= ~(1U << 9U);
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
    while ((otgReg(OTG_GRSTCTL_OFF) & GRSTCTL_TXFFLSH) != 0U && guard < 1000000U) {
        ++guard;
        nopDelay();
    }
}

void flushRxFifo() {
    otgReg(OTG_GRSTCTL_OFF) = GRSTCTL_RXFFLSH;
    uint32_t guard = 0U;
    while ((otgReg(OTG_GRSTCTL_OFF) & GRSTCTL_RXFFLSH) != 0U && guard < 1000000U) {
        ++guard;
        nopDelay();
    }
}

void resetEp0TransferState() {
    g_ep0TxPtr = nullptr;
    g_ep0TxRemaining = 0U;
    g_ep0TxNeedsZeroZlp = false;
    g_ep0ExpectOutData = false;
    g_ep0StatusThenSetup = false;
}

void armEp0OutSetup() {
    otgReg(OTG_DOEPCTL0_OFF) &= ~DOEPCTL_STALL;
    otgReg(OTG_DOEPTSIZ0_OFF) = (3U << 29) | (1U << 19) | 8U;
    otgReg(OTG_DOEPCTL0_OFF) |= (DOEPCTL_EPENA | DOEPCTL_CNAK);
}

void armEp0OutData(uint16_t len) {
    const uint16_t n = (len > XFIRE_EP_SIZE) ? XFIRE_EP_SIZE : len;
    otgReg(OTG_DOEPCTL0_OFF) &= ~DOEPCTL_STALL;
    otgReg(OTG_DOEPTSIZ0_OFF) = (1U << 19) | n;
    otgReg(OTG_DOEPCTL0_OFF) |= (DOEPCTL_EPENA | DOEPCTL_CNAK);
}

void armEp1Out64(bool forceData0) {
    otgReg(OTG_DOEPTSIZ1_OFF) = (1U << 19) | XFIRE_EP_SIZE;
    uint32_t ctl = (otgReg(OTG_DOEPCTL1_OFF) & ~0x7FFU) |
                   DOEPCTL_USBAEP | DOEPCTL_EPTYP_INTR |
                   DOEPCTL_CNAK | DOEPCTL_EPENA | XFIRE_EP_SIZE;
    if (forceData0) {
        ctl |= DOEPCTL_SD0PID;
    }
    otgReg(OTG_DOEPCTL1_OFF) = ctl;
}

void startEp0Chunk() {
    const uint16_t rem = g_ep0TxRemaining;
    if (rem > 0U && g_ep0TxPtr != nullptr) {
        const uint16_t chunk = (rem > XFIRE_EP_SIZE) ? XFIRE_EP_SIZE : rem;
        otgReg(OTG_DIEPCTL0_OFF) = (otgReg(OTG_DIEPCTL0_OFF) & ~(DIEPCTL_STALL | 3U)) |
                                   DIEPCTL_MPS0_64 | DIEPCTL_CNAK | DIEPCTL_EPENA;
        otgReg(OTG_DIEPTSIZ0_OFF) = (1U << 19) | chunk;
        writeFifo(0U, g_ep0TxPtr, chunk);
        g_ep0TxPtr += chunk;
        g_ep0TxRemaining = static_cast<uint16_t>(rem - chunk);
    } else if (g_ep0TxNeedsZeroZlp) {
        g_ep0TxNeedsZeroZlp = false;
        otgReg(OTG_DIEPCTL0_OFF) = (otgReg(OTG_DIEPCTL0_OFF) & ~(DIEPCTL_STALL | 3U)) |
                                   DIEPCTL_MPS0_64 | DIEPCTL_CNAK | DIEPCTL_EPENA;
        otgReg(OTG_DIEPTSIZ0_OFF) = (1U << 19) | 0U;
    }
}

void sendEp0In(const uint8_t* data, uint16_t len, uint16_t reqLen) {
    const uint16_t total = (len < reqLen) ? len : reqLen;
    g_ep0TxPtr = data;
    g_ep0TxRemaining = total;
    g_ep0TxNeedsZeroZlp = (total > 0U) && ((total % XFIRE_EP_SIZE) == 0U) && (reqLen > total);
    startEp0Chunk();
}

void sendEp0ZeroStatus(bool armSetupAfterXfrc = false) {
    resetEp0TransferState();
    g_ep0StatusThenSetup = armSetupAfterXfrc;
    otgReg(OTG_DIEPCTL0_OFF) = (otgReg(OTG_DIEPCTL0_OFF) & ~(DIEPCTL_STALL | 3U)) |
                               DIEPCTL_MPS0_64 | DIEPCTL_CNAK | DIEPCTL_EPENA;
    otgReg(OTG_DIEPTSIZ0_OFF) = (1U << 19) | 0U;
}

void stallEp0() {
    resetEp0TransferState();
    otgReg(OTG_DIEPCTL0_OFF) |= DIEPCTL_STALL;
    otgReg(OTG_DOEPCTL0_OFF) |= DOEPCTL_STALL;
}

const uint8_t* buildStringDesc(uint8_t index, uint16_t& outLen) {
    if (index == 0U) {
        outLen = sizeof(kLangDesc);
        return kLangDesc;
    }

    char serialBuf[36] = {0};
    const char* s = nullptr;

    if (index == 1U || index == 2U) {
        s = "XFire";
    } else if (index == 3U) {
        static constexpr char kHex[] = "0123456789ABCDEF";
        size_t pos = 0U;
        const char prefix[] = "BP411-R";
        for (size_t i = 0U; prefix[i] != '\0' && pos < sizeof(serialBuf) - 1U; ++i) {
            serialBuf[pos++] = prefix[i];
        }
        serialBuf[pos++] = g_mcuRevChar;
        serialBuf[pos++] = '-';
        serialBuf[pos++] = kHex[(g_mcuRevId >> 12) & 0xFU];
        serialBuf[pos++] = kHex[(g_mcuRevId >> 8) & 0xFU];
        serialBuf[pos++] = kHex[(g_mcuRevId >> 4) & 0xFU];
        serialBuf[pos++] = kHex[g_mcuRevId & 0xFU];
        const char suffix[] = "-48M";
        for (size_t i = 0U; suffix[i] != '\0' && pos < sizeof(serialBuf) - 1U; ++i) {
            serialBuf[pos++] = suffix[i];
        }
        serialBuf[pos] = '\0';
        s = serialBuf;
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
    resetEp0TransferState();

    if (g_stage < 5U || g_stage == 8U || g_stage == 9U) {
        g_stage = 5U;
    }

    const uint8_t reqType = bmRequestType & 0x60U;

    if (reqType == 0x00U) {
        if (bRequest == 0x00U) {
            static const uint8_t statusResp[2] = {0x00U, 0x00U};
            sendEp0In(statusResp, sizeof(statusResp), wLength);
            return;
        }
        if (bRequest == 0x05U) {
            g_pendingSetAddr = static_cast<uint8_t>(wValue & 0x7FU);
            g_hasPendingAddr = true;
            sendEp0ZeroStatus(true);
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
                stallEp0();
                return;
            }
            if (descType == 0x22U) {
                sendEp0In(kXfireHidReportDesc, kHidReportDescLen, wLength);
                return;
            }
            stallEp0();
            return;
        }
        if (bRequest == 0x08U) {
            const uint8_t cfgVal = g_usbConfigured ? 1U : 0U;
            sendEp0In(&cfgVal, 1U, wLength);
            return;
        }
        if (bRequest == 0x09U) {
            g_usbConfigured = ((wValue & 0xFFU) != 0U);
            g_txBusy = false;
            g_hasPendingTx = false;
            if (g_usbConfigured) {
                g_stage = 6U;
                otgReg(OTG_DIEPCTL1_OFF) = DIEPCTL_USBAEP | DIEPCTL_EPTYP_INTR |
                                             DIEPCTL_SD0PID | DIEPCTL_SNAK | XFIRE_EP_SIZE;
                armEp1Out64(true);
            } else {
                g_stage = g_sofActive ? 4U : (g_pll48Locked ? 3U : 2U);
                otgReg(OTG_DIEPCTL1_OFF) = 0U;
                otgReg(OTG_DOEPCTL1_OFF) = 0U;
            }
            sendEp0ZeroStatus(true);
            return;
        }
        if (bRequest == 0x0AU) {
            const uint8_t altSetting = 0U;
            sendEp0In(&altSetting, 1U, wLength);
            return;
        }
        stallEp0();
        return;
    }

    if (reqType == 0x20U) {
        if (bRequest == 0x0AU) {
            sendEp0ZeroStatus(true);
            return;
        }
        if (bRequest == 0x09U) {
            if (wLength > 0U && wLength <= XFIRE_EP_SIZE) {
                g_ep0ExpectOutData = true;
                armEp0OutData(wLength);
            } else {
                sendEp0ZeroStatus(true);
            }
            return;
        }
        if (bRequest == 0x01U || bRequest == 0x02U) {
            static const uint8_t zeroResp[4] = {0};
            const uint16_t respLen = (wLength < sizeof(zeroResp)) ? wLength : static_cast<uint16_t>(sizeof(zeroResp));
            sendEp0In(zeroResp, respLen, wLength);
            return;
        }
        stallEp0();
        return;
    }

    stallEp0();
}

void onUsbReset() {
    g_usbConfigured = false;
    g_pendingSetAddr = 0U;
    g_hasPendingAddr = false;
    g_txBusy = false;
    g_hasPendingTx = false;
    g_hasNewRx = false;
    g_sofMarkRequested = false;
    resetEp0TransferState();

    if (g_pll48Locked && g_stage != 8U) {
        g_stage = g_sofActive ? 4U : 3U;
    }

    otgReg(OTG_DIEPCTL1_OFF) = 0U;
    otgReg(OTG_DOEPCTL1_OFF) = 0U;

    ++g_resetCount;

    applyUsbPhyPowerAndVbus();
    otgReg(OTG_GUSBCFG_OFF) &= ~(GUSBCFG_TOCAL_MASK | (0xFU << 10));
    otgReg(OTG_GUSBCFG_OFF) |= (GUSBCFG_PHYSEL | GUSBCFG_TRDT_16BIT | GUSBCFG_FDMOD);

    flushTxFifo(16U);
    flushRxFifo();

    otgReg(OTG_DIEPINT0_OFF) = 0xFFU;
    otgReg(OTG_DIEPINT1_OFF) = 0xFFU;
    otgReg(OTG_DOEPINT0_OFF) = 0xFFU;
    otgReg(OTG_DOEPINT1_OFF) = 0xFFU;

    otgReg(OTG_DCFG_OFF) = (otgReg(OTG_DCFG_OFF) & ~((0x7FU << 4) | 3U)) | 3U;
    otgReg(OTG_DIEPCTL0_OFF) = (otgReg(OTG_DIEPCTL0_OFF) & ~3U) | DIEPCTL_MPS0_64;

    otgReg(OTG_GRXFSIZ_OFF)  = 128U;
    otgReg(OTG_DIEPTXF0_OFF) = (32U << 16) | 128U;
    otgReg(OTG_DIEPTXF1_OFF) = (32U << 16) | 160U;

    otgReg(OTG_DAINTMSK_OFF)  = (1U << 0) | (1U << 1) | (1U << 16) | (1U << 17);
    otgReg(OTG_DOEPMSK_OFF)   = DOEPINT_XFRC | DOEPINT_STUP;
    otgReg(OTG_DIEPMSK_OFF)   = DIEPINT_XFRC;

    armEp0OutSetup();
}

bool initXfireUsbHid() {
    nvic()->ICER[OTG_FS_IRQ_NUM >> 5U] = (1U << (OTG_FS_IRQ_NUM & 31U));
    nvic()->ICPR[OTG_FS_IRQ_NUM >> 5U] = (1U << (OTG_FS_IRQ_NUM & 31U));

    rcc()->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
    (void)rcc()->APB2ENR;

    rcc()->AHB2RSTR |= RCC_AHB2RSTR_OTGFSRST;
    spinNops(4000U);
    rcc()->AHB2RSTR &= ~RCC_AHB2RSTR_OTGFSRST;

    rcc()->AHB2ENR |= RCC_AHB2ENR_OTGFSEN;
    (void)rcc()->AHB2ENR;

    applyUsbPhyPowerAndVbus();
    otgReg(OTG_DCTL_OFF) |= DCTL_SDIS;
    delayMs(500U);

    otgReg(OTG_GRSTCTL_OFF) |= GRSTCTL_CSRST;
    uint32_t rstGuard = 0U;
    bool csrResetDone = false;
    while (rstGuard < 1000000U) {
        if ((otgReg(OTG_GRSTCTL_OFF) & GRSTCTL_CSRST) == 0U) {
            csrResetDone = true;
            break;
        }
        ++rstGuard;
        nopDelay();
    }
    if (!csrResetDone) {
        return false;
    }
    delayMs(500U);

    applyUsbPhyPowerAndVbus();
    otgReg(OTG_GUSBCFG_OFF) &= ~(GUSBCFG_TOCAL_MASK | (0xFU << 10));
    otgReg(OTG_GUSBCFG_OFF) |= (GUSBCFG_PHYSEL | GUSBCFG_TRDT_16BIT | GUSBCFG_FDMOD);
    delayMs(500U);

    otgReg(OTG_DCFG_OFF) = (otgReg(OTG_DCFG_OFF) & ~((0x7FU << 4) | 3U)) | 3U;

    otgReg(OTG_GINTSTS_OFF) = 0xFFFFFFFFUL;
    otgReg(OTG_GINTMSK_OFF) = GINT_SOF | GINT_USBRST | GINT_ENUMDNE | GINT_RXFLVL |
                              GINT_IEPINT | GINT_OEPINT | GINT_USBSUSP | GINT_WKUPIINT;
    otgReg(OTG_GAHBCFG_OFF) |= (GAHBCFG_GINTMSK | GAHBCFG_TXFELVL);

    nvic()->IP[OTG_FS_IRQ_NUM] = (5U << 4);
    nvic()->ISER[OTG_FS_IRQ_NUM >> 5U] = (1U << (OTG_FS_IRQ_NUM & 31U));

    otgReg(OTG_DCTL_OFF) &= ~DCTL_SDIS;
    return true;
}

bool tryFlushPendingTxUnlocked() {
    if (!g_usbConfigured || g_txBusy || !g_hasPendingTx) {
        return false;
    }
    g_txBusy = true;
    g_hasPendingTx = false;
    otgReg(OTG_DIEPTSIZ1_OFF) = (1U << 19) | XFIRE_EP_SIZE;
    otgReg(OTG_DIEPCTL1_OFF)  = (otgReg(OTG_DIEPCTL1_OFF) & ~0x7FFU) |
                                 DIEPCTL_USBAEP | DIEPCTL_EPTYP_INTR |
                                 DIEPCTL_CNAK | DIEPCTL_EPENA | XFIRE_EP_SIZE;
    writeFifo(1U, g_txBuf, XFIRE_EP_SIZE);
    return true;
}

void buildResponsePacket(const uint8_t inData[XFIRE_EP_SIZE], uint8_t outData[XFIRE_EP_SIZE], uint32_t seq) {
    memset(outData, 0, XFIRE_EP_SIZE);
    outData[0] = static_cast<uint8_t>('X');
    outData[1] = static_cast<uint8_t>('F');
    outData[2] = static_cast<uint8_t>((seq >> 24) & 0xFFU);
    outData[3] = static_cast<uint8_t>((seq >> 16) & 0xFFU);
    outData[4] = static_cast<uint8_t>((seq >> 8) & 0xFFU);
    outData[5] = static_cast<uint8_t>(seq & 0xFFU);

    for (size_t i = 6U; i < XFIRE_EP_SIZE; ++i) {
        outData[i] = static_cast<uint8_t>(inData[i] ^ 0xA5U);
    }
}

void handleUsbInterrupt() {
    applyUsbPhyPowerAndVbus();

    uint32_t gintsts = otgReg(OTG_GINTSTS_OFF) & otgReg(OTG_GINTMSK_OFF);

    if ((gintsts & GINT_SOF) != 0U) {
        otgReg(OTG_GINTSTS_OFF) = GINT_SOF;
        ++g_sofCount;
        g_lastSofMs = g_tickMs;
        g_sofActive = true;
        g_sofEverSeen = true;
        g_sofMarkRequested = true;
        if (g_stage < 4U || g_stage == 9U) {
            g_stage = 4U;
        }
    }

    gintsts = otgReg(OTG_GINTSTS_OFF) & otgReg(OTG_GINTMSK_OFF);
    if ((gintsts & GINT_USBRST) != 0U) {
        otgReg(OTG_GINTSTS_OFF) = GINT_USBRST;
        onUsbReset();
    }

    gintsts = otgReg(OTG_GINTSTS_OFF) & otgReg(OTG_GINTMSK_OFF);
    if ((gintsts & GINT_ENUMDNE) != 0U) {
        otgReg(OTG_GINTSTS_OFF) = GINT_ENUMDNE;
        otgReg(OTG_DIEPCTL0_OFF) = (otgReg(OTG_DIEPCTL0_OFF) & ~3U) | DIEPCTL_MPS0_64;
        armEp0OutSetup();
    }

    uint32_t rxGuard = 0U;
    while (((otgReg(OTG_GINTSTS_OFF) & otgReg(OTG_GINTMSK_OFF) & GINT_RXFLVL) != 0U) && rxGuard < 32U) {
        ++rxGuard;
        if (g_stage < 5U || g_stage == 9U) {
            g_stage = 5U;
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
                if (!g_hasNewRx) {
                    memset(g_rxBuf, 0, XFIRE_EP_SIZE);
                    readFifoWords(g_rxBuf, n);
                    g_hasNewRx = true;
                } else {
                    uint8_t discard[XFIRE_EP_SIZE];
                    readFifoWords(discard, n);
                }
            } else if (epnum == 0U && g_ep0ExpectOutData) {
                const uint16_t n = (bcnt < sizeof(g_ep0OutBuf)) ? bcnt : static_cast<uint16_t>(sizeof(g_ep0OutBuf));
                memset(g_ep0OutBuf, 0, sizeof(g_ep0OutBuf));
                readFifoWords(g_ep0OutBuf, n);
                if (!g_hasNewRx) {
                    memset(g_rxBuf, 0, XFIRE_EP_SIZE);
                    memcpy(g_rxBuf, g_ep0OutBuf, (n < XFIRE_EP_SIZE) ? n : XFIRE_EP_SIZE);
                    g_hasNewRx = true;
                }
                sendEp0ZeroStatus(true);
            } else {
                uint8_t dummy[64];
                readFifoWords(dummy, (bcnt < sizeof(dummy)) ? bcnt : sizeof(dummy));
            }
        }
    }

    gintsts = otgReg(OTG_GINTSTS_OFF) & otgReg(OTG_GINTMSK_OFF);
    if ((gintsts & GINT_IEPINT) != 0U) {
        const uint32_t daint = otgReg(OTG_DAINT_OFF) & otgReg(OTG_DAINTMSK_OFF);
        if ((daint & (1U << 0)) != 0U) {
            const uint32_t ep0int = otgReg(OTG_DIEPINT0_OFF);
            otgReg(OTG_DIEPINT0_OFF) = ep0int;
            if ((ep0int & DIEPINT_XFRC) != 0U) {
                if (g_ep0TxRemaining > 0U || g_ep0TxNeedsZeroZlp) {
                    startEp0Chunk();
                } else {
                    if (g_hasPendingAddr) {
                        g_hasPendingAddr = false;
                        otgReg(OTG_DCFG_OFF) &= ~(0x7FU << 4);
                        otgReg(OTG_DCFG_OFF) |= (static_cast<uint32_t>(g_pendingSetAddr) << 4);
                    }
                    if (g_ep0StatusThenSetup) {
                        g_ep0StatusThenSetup = false;
                        armEp0OutSetup();
                    }
                }
            }
        }
        if ((daint & (1U << 1)) != 0U) {
            const uint32_t ep1int = otgReg(OTG_DIEPINT1_OFF);
            otgReg(OTG_DIEPINT1_OFF) = ep1int;
            if ((ep1int & DIEPINT_XFRC) != 0U) {
                g_txBusy = false;
                (void)tryFlushPendingTxUnlocked();
            }
        }
    }

    gintsts = otgReg(OTG_GINTSTS_OFF) & otgReg(OTG_GINTMSK_OFF);
    if ((gintsts & GINT_OEPINT) != 0U) {
        if (g_stage < 5U || g_stage == 9U) {
            g_stage = 5U;
        }
        const uint32_t daint = otgReg(OTG_DAINT_OFF) & otgReg(OTG_DAINTMSK_OFF);
        if ((daint & (1U << 16)) != 0U) {
            const uint32_t doep0 = otgReg(OTG_DOEPINT0_OFF);
            otgReg(OTG_DOEPINT0_OFF) = doep0;
            if ((doep0 & DOEPINT_STUP) != 0U) {
                resetEp0TransferState();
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

    gintsts = otgReg(OTG_GINTSTS_OFF) & otgReg(OTG_GINTMSK_OFF);
    if ((gintsts & (GINT_USBSUSP | GINT_WKUPIINT)) != 0U) {
        otgReg(OTG_GINTSTS_OFF) = (gintsts & (GINT_USBSUSP | GINT_WKUPIINT));
    }
}

} // namespace

extern "C" void HardFault_Handler(void) {
    rcc()->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;
    gpioC()->MODER &= ~(3U << (LED_PIN_NUM * 2U));
    gpioC()->MODER |=  (1U << (LED_PIN_NUM * 2U));
    while (true) {
        ledOn();
        spinNops(4500000U);
        ledOff();
        spinNops(4500000U);
    }
}

extern "C" void Default_Handler(void) {
    rcc()->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;
    gpioC()->MODER &= ~(3U << (LED_PIN_NUM * 2U));
    gpioC()->MODER |=  (1U << (LED_PIN_NUM * 2U));
    while (true) {
        ledOn();
        spinNops(9000000U);
        ledOff();
        spinNops(9000000U);
    }
}

extern "C" __attribute__((naked, noreturn)) void Reset_Handler(void) {
    __asm volatile(
        ".syntax unified\n"
        ".thumb\n"
        "ldr sp, =_estack\n"
        "bl SystemInit\n"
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

    (void)startHsePll48();
}

extern "C" void SysTick_Handler(void) {
    ++g_tickMs;
}

extern "C" void OTG_FS_IRQHandler(void) {
    handleUsbInterrupt();
}

using IsrHandlerFn = void (*)(void);

extern "C" __attribute__((section(".isr_vector"), aligned(4), used))
const IsrHandlerFn g_vectorTable[VECTOR_TABLE_WORDS] = {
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
    Default_Handler, Default_Handler, OTG_FS_WKUP_IRQHandler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, OTG_FS_IRQHandler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler
};

static_assert((16U + OTG_FS_IRQ_NUM) == 83U, "OTG_FS_IRQHandler vector index mismatch");
static_assert((16U + OTG_FS_WKUP_IRQ_NUM) == 58U, "OTG_FS_WKUP_IRQHandler vector index mismatch");

int main(void) {
    configureSysTick();
    configureGpio();
    readMcuRevisionInfo();

    if (g_pll48Locked) {
        g_stage = 3U;
    } else if (g_clockFailReason == 2U || g_clockFailReason == 3U) {
        g_stage = 7U;
    } else {
        g_stage = 2U;
    }
    indicateStageBlocking(g_stage);

    if (!initXfireUsbHid()) {
        g_stage = 8U;
    }

    const uint32_t t0 = getTickMs();
    g_blinkTarget     = g_stage;
    g_blinkDonePulses = 0U;
    g_blinkMarkMs     = t0;
    g_lastSofMarkMs   = t0;
    g_blinkPhase      = BlinkPhase::StagePause;
    ledOff();

    while (true) {
        updateOrderedBlink(getTickMs());

        bool haveRx = false;
        uint8_t localRx[XFIRE_EP_SIZE] = {0};
        {
            const uint32_t primask = enterCritical();
            if (g_hasNewRx) {
                memcpy(localRx, g_rxBuf, XFIRE_EP_SIZE);
                g_hasNewRx = false;
                haveRx = true;
            }
            exitCritical(primask);
        }

        if (haveRx) {
            const uint32_t primask = enterCritical();
            const uint32_t seq = g_pktCounter;
            ++g_pktCounter;
            buildResponsePacket(localRx, g_txBuf, seq);
            g_hasPendingTx = true;
            (void)tryFlushPendingTxUnlocked();
            exitCritical(primask);
        }
    }
}
