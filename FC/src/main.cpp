#include <stddef.h>
#include <stdint.h>

namespace {

constexpr uint32_t kSysClkHz      = 48000000U;
constexpr uint32_t kHelloPeriodMs = 2000U;
constexpr uint32_t kClockTimeout  = 1500000U;
constexpr uint32_t kStepSpin16M   = 1500000U;
constexpr uint32_t kStepSpin48M   = kStepSpin16M * 3U;

// PLL под кварц HSE = 25 МГц (BlackPill F401 / F411, PLL48CLK = 48 МГц):
// VCO = 25 МГц / 25 * 192 = 192 МГц
// SYSCLK = 192 / 4 = 48 МГц
// USB (PLL48CLK) = 192 / 4 = 48 МГц
constexpr uint32_t kHseMhz      = 25U;
constexpr uint32_t kPllM        = 25U;
constexpr uint32_t kPllN        = 192U;
constexpr uint32_t kPllPDiv     = 4U;
constexpr uint32_t kPllQ        = 4U;
constexpr uint32_t kUsbTrdt     = 6U;  // HCLK = 48 МГц (>= 32 МГц) -> TRDT = 6 (RM0368 / RM0383)

constexpr uintptr_t kAhb1Base     = 0x40020000UL;
constexpr uintptr_t kAhb2Base     = 0x50000000UL;
constexpr uintptr_t kFlashBase    = 0x08000000UL;
constexpr uintptr_t kUsbBase      = kAhb2Base + 0x00000UL;
constexpr uintptr_t kScsBase      = 0xE000E000UL;
constexpr uintptr_t kDbgIdcodeAdr = 0xE0042000UL;
constexpr uintptr_t kFlashSizeAdr = 0x1FFF7A22UL;

// Единый размер пакета 64 байта для всех эндпоинтов (EP0, EP1 OUT/IN, EP2 IN)
constexpr uint8_t kUsbMps    = 64U;
constexpr int32_t kOtgFsIrqn = 67;

enum class ChipType : uint8_t {
  Unknown = 0U,
  F401    = 1U,
  F411    = 2U
};

struct DiagInfo {
  ChipType chip;
  uint16_t dev_id;
  uint16_t flash_kb;
  uint16_t src_mhz;
  bool     from_hsi;
};

struct GpioRegs {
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

struct RccRegs {
  volatile uint32_t CR;
  volatile uint32_t PLLCFGR;
  volatile uint32_t CFGR;
  volatile uint32_t CIR;
  volatile uint32_t AHB1RSTR;
  volatile uint32_t AHB2RSTR;
  volatile uint32_t AHB3RSTR;
  uint32_t          RES0;
  volatile uint32_t APB1RSTR;
  volatile uint32_t APB2RSTR;
  uint32_t          RES1[2];
  volatile uint32_t AHB1ENR;
  volatile uint32_t AHB2ENR;
  volatile uint32_t AHB3ENR;
  uint32_t          RES2;
  volatile uint32_t APB1ENR;
  volatile uint32_t APB2ENR;
};

struct FlashRegs {
  volatile uint32_t ACR;
  volatile uint32_t KEYR;
  volatile uint32_t OPTKEYR;
  volatile uint32_t SR;
  volatile uint32_t CR;
  volatile uint32_t OPTCR;
};

struct ScbRegs {
  volatile uint32_t CPUID;
  volatile uint32_t ICSR;
  volatile uint32_t VTOR;
  volatile uint32_t AIRCR;
  volatile uint32_t SCR;
  volatile uint32_t CCR;
  volatile uint8_t  SHP[12];
  volatile uint32_t SHCSR;
  volatile uint32_t CFSR;
  volatile uint32_t HFSR;
  volatile uint32_t DFSR;
  volatile uint32_t MMAR;
  volatile uint32_t BFAR;
  volatile uint32_t AFSR;
  uint32_t          RES0[18];
  volatile uint32_t CPACR;
};

struct SysTickRegs {
  volatile uint32_t CTRL;
  volatile uint32_t LOAD;
  volatile uint32_t VAL;
  volatile uint32_t CALIB;
};

struct NvicRegs {
  volatile uint32_t ISER[8];
  uint32_t          RES0[24];
  volatile uint32_t ICER[8];
  uint32_t          RES1[24];
  volatile uint32_t ISPR[8];
  uint32_t          RES2[24];
  volatile uint32_t ICPR[8];
  uint32_t          RES3[24];
  volatile uint32_t IABR[8];
  uint32_t          RES4[56];
  volatile uint8_t  IP[240];
};

struct UsbGlobalRegs {
  volatile uint32_t GOTGCTL;
  volatile uint32_t GOTGINT;
  volatile uint32_t GAHBCFG;
  volatile uint32_t GUSBCFG;
  volatile uint32_t GRSTCTL;
  volatile uint32_t GINTSTS;
  volatile uint32_t GINTMSK;
  volatile uint32_t GRXSTSR;
  volatile uint32_t GRXSTSP;
  volatile uint32_t GRXFSIZ;
  volatile uint32_t DIEPTXF0;
  volatile uint32_t HNPTXSTS;
  uint32_t          RES0[2];
  volatile uint32_t GCCFG;
  volatile uint32_t CID;
  uint32_t          RES1[48];
  volatile uint32_t HPTXFSIZ;
  volatile uint32_t DIEPTXF[15];
};

struct UsbDeviceRegs {
  volatile uint32_t DCFG;
  volatile uint32_t DCTL;
  volatile uint32_t DSTS;
  uint32_t          RES0;
  volatile uint32_t DIEPMSK;
  volatile uint32_t DOEPMSK;
  volatile uint32_t DAINT;
  volatile uint32_t DAINTMSK;
};

struct UsbInEpRegs {
  volatile uint32_t DIEPCTL;
  uint32_t          RES0;
  volatile uint32_t DIEPINT;
  uint32_t          RES1;
  volatile uint32_t DIEPTSIZ;
  volatile uint32_t DIEPDMA;
  volatile uint32_t DTXFSTS;
  uint32_t          RES2;
};

struct UsbOutEpRegs {
  volatile uint32_t DOEPCTL;
  uint32_t          RES0;
  volatile uint32_t DOEPINT;
  uint32_t          RES1;
  volatile uint32_t DOEPTSIZ;
  volatile uint32_t DOEPDMA;
  uint32_t          RES2[2];
};

struct __attribute__((packed)) SetupPkt {
  uint8_t  bmRequestType;
  uint8_t  bRequest;
  uint16_t wValue;
  uint16_t wIndex;
  uint16_t wLength;
};

struct __attribute__((packed)) LineCoding {
  uint32_t dwDTERate;
  uint8_t  bCharFormat;
  uint8_t  bParityType;
  uint8_t  bDataBits;
};

static_assert(sizeof(SetupPkt) == 8U, "SetupPkt must be 8 bytes");
static_assert(sizeof(LineCoding) == 7U, "LineCoding must be 7 bytes");

inline GpioRegs *gpioA()      { return reinterpret_cast<GpioRegs *>(kAhb1Base + 0x0000UL); }
inline GpioRegs *gpioC()      { return reinterpret_cast<GpioRegs *>(kAhb1Base + 0x0800UL); }
inline RccRegs *rcc()         { return reinterpret_cast<RccRegs *>(kAhb1Base + 0x3800UL); }
inline FlashRegs *flash()     { return reinterpret_cast<FlashRegs *>(kAhb1Base + 0x3C00UL); }
inline ScbRegs *scb()         { return reinterpret_cast<ScbRegs *>(kScsBase + 0x0D00UL); }
inline SysTickRegs *systick() { return reinterpret_cast<SysTickRegs *>(kScsBase + 0x0010UL); }
inline NvicRegs *nvic()       { return reinterpret_cast<NvicRegs *>(kScsBase + 0x0100UL); }
inline UsbGlobalRegs *usbG()  { return reinterpret_cast<UsbGlobalRegs *>(kUsbBase); }
inline UsbDeviceRegs *usbD()  { return reinterpret_cast<UsbDeviceRegs *>(kUsbBase + 0x800UL); }
inline UsbInEpRegs *epIn(uint8_t n) {
  return reinterpret_cast<UsbInEpRegs *>(kUsbBase + 0x900UL + (n * 0x20UL));
}
inline UsbOutEpRegs *epOut(uint8_t n) {
  return reinterpret_cast<UsbOutEpRegs *>(kUsbBase + 0xB00UL + (n * 0x20UL));
}
inline volatile uint32_t *fifo(uint8_t n) {
  return reinterpret_cast<volatile uint32_t *>(kUsbBase + 0x1000UL + (n * 0x1000UL));
}

// Device Descriptor: 18 байт (USB CDC ACM, EP0 MaxPacketSize = 64)
constexpr uint8_t kDevDesc[] = {
    18U, 0x01U, 0x00U, 0x02U, 0x02U, 0x02U, 0x00U, kUsbMps,
    0x83U, 0x04U, 0x40U, 0x57U, 0x00U, 0x02U, 0U, 2U, 0U, 1U
};

// Configuration Descriptor: 9 + 9 + 5 + 5 + 4 + 5 + 7 + 9 + 7 + 7 = 67 байт
// Все эндпоинты (EP2 IN, EP1 OUT, EP1 IN) имеют wMaxPacketSize = 64 байта
constexpr uint16_t kCfgTotalLen = 67U;
constexpr uint8_t kCfgDesc[] = {
    9U, 0x02U, static_cast<uint8_t>(kCfgTotalLen & 0xFFU),
               static_cast<uint8_t>((kCfgTotalLen >> 8U) & 0xFFU),
    2U, 1U, 0U, 0xC0U, 50U,
    9U, 0x04U, 0U, 0U, 1U, 0x02U, 0x02U, 0x01U, 0U,
    5U, 0x24U, 0x00U, 0x10U, 0x01U,
    5U, 0x24U, 0x01U, 0x00U, 0x01U,
    4U, 0x24U, 0x02U, 0x02U,
    5U, 0x24U, 0x06U, 0x00U, 0x01U,
    7U, 0x05U, 0x82U, 0x03U, kUsbMps, 0x00U, 16U,
    9U, 0x04U, 1U, 0U, 2U, 0x0AU, 0x00U, 0x00U, 0U,
    7U, 0x05U, 0x01U, 0x02U, kUsbMps, 0x00U, 0U,
    7U, 0x05U, 0x81U, 0x02U, kUsbMps, 0x00U, 0U
};

// String Descriptor 0 (LANGID 0x0409): 4 байта
constexpr uint8_t kLangDesc[] = { 4U, 0x03U, 0x09U, 0x04U };

// String Descriptor 2 ("BlackPill" = 9 символов * 2 + 2 = 20 байт)
constexpr uint8_t kProdDesc[] = {
    20U, 0x03U,
    'B', 0U, 'l', 0U, 'a', 0U, 'c', 0U, 'k', 0U, 'P', 0U, 'i', 0U, 'l', 0U, 'l', 0U
};

constexpr uint8_t kZeroStatus[2] = { 0x00U, 0x00U };
constexpr uint8_t kZeroAlt[1]    = { 0x00U };

static_assert(sizeof(kDevDesc) == 18U && kDevDesc[0] == 18U, "kDevDesc length mismatch");
static_assert(sizeof(kCfgDesc) == kCfgTotalLen && kCfgDesc[0] == 9U, "kCfgDesc length mismatch");
static_assert(sizeof(kLangDesc) == 4U && kLangDesc[0] == 4U, "kLangDesc length mismatch");
static_assert(sizeof(kProdDesc) == 20U && kProdDesc[0] == 20U, "kProdDesc length mismatch");

volatile uint32_t g_ms = 0U;
volatile bool     g_host_polled = false;
volatile bool     g_configured = false;
volatile bool     g_dtr_open = false;
volatile bool     g_tx_busy = false;
volatile bool     g_has_addr = false;
volatile uint8_t  g_addr = 0U;
volatile bool     g_set_lc = false;
volatile uint16_t g_lc_rx_len = 0U;
volatile bool     g_mon_enabled = true;
volatile uint32_t g_led_pulse_until_ms = 0U;
volatile uint32_t g_ep0_in_xfrc_cnt = 0U;

const uint8_t * volatile g_ep0_tx_ptr = nullptr;
volatile uint16_t        g_ep0_tx_rem = 0U;
volatile bool            g_ep0_need_zlp = false;

LineCoding g_lc = {115200U, 0U, 0U, 8U};
uint8_t    g_ep0_buf[kUsbMps];
uint8_t    g_rx_buf[kUsbMps];
uint8_t    g_tx_buf[kUsbMps];

char          g_cmd_line[kUsbMps] = {0};
size_t        g_cmd_pos = 0U;
volatile bool g_cmd_ready = false;
char          g_cmd_copy[kUsbMps] = {0};

void copy(void *dst, const void *src, size_t n) {
  uint8_t *d = static_cast<uint8_t *>(dst);
  const uint8_t *s = static_cast<const uint8_t *>(src);
  for (size_t i = 0U; i < n; ++i) d[i] = s[i];
}

bool strEq(const char *a, const char *b) {
  size_t i = 0U;
  while (a[i] != '\0' && b[i] != '\0') {
    if (a[i] != b[i]) return false;
    ++i;
  }
  return a[i] == b[i];
}

void appendStr(char *dst, size_t &pos, size_t cap, const char *s) {
  for (size_t i = 0U; s[i] != '\0' && pos + 1U < cap; ++i) {
    dst[pos++] = s[i];
  }
  dst[pos] = '\0';
}

void appendUint(char *dst, size_t &pos, size_t cap, uint32_t val) {
  char tmp[12];
  size_t n = 0U;
  if (val == 0U) {
    tmp[n++] = '0';
  } else {
    while (val > 0U && n < sizeof(tmp)) {
      tmp[n++] = static_cast<char>('0' + (val % 10U));
      val /= 10U;
    }
  }
  while (n > 0U) {
    --n;
    if (pos + 1U < cap) dst[pos++] = tmp[n];
  }
  dst[pos] = '\0';
}

void appendHex16(char *dst, size_t &pos, size_t cap, uint16_t val) {
  static const char kHex[] = "0123456789ABCDEF";
  appendStr(dst, pos, cap, "0x");
  for (int shift = 12; shift >= 0; shift -= 4) {
    if (pos + 1U < cap) dst[pos++] = kHex[(val >> shift) & 0xFU];
  }
  dst[pos] = '\0';
}

void ledInit() {
  rcc()->AHB1ENR |= (1U << 2U);
  gpioC()->MODER &= ~(3U << (13U * 2U));
  gpioC()->MODER |= (1U << (13U * 2U));
  gpioC()->BSRR = (1U << 13U);
}

void ledSet(bool on) {
  gpioC()->BSRR = on ? (1U << (13U + 16U)) : (1U << 13U);
}

void spinWait(uint32_t n) {
  while (n > 0U) {
    __asm volatile("nop");
    --n;
  }
}

void blinkOnce(uint32_t spin_count) {
  ledSet(true);
  spinWait(spin_count);
  ledSet(false);
  spinWait(spin_count);
}

void blinkStep(uint8_t step_count, uint32_t spin_count) {
  for (uint8_t i = 0U; i < step_count; ++i) {
    blinkOnce(spin_count);
  }
  spinWait(spin_count);
}

[[noreturn]] void haltOnInternalClockOnly() {
  blinkOnce(kStepSpin16M);
  while (1) {
    __asm volatile("nop");
  }
}

uint32_t millis() {
  __asm volatile("cpsid i" ::: "memory");
  const uint32_t t = g_ms;
  __asm volatile("cpsie i" ::: "memory");
  return t;
}

void triggerLedPulse(uint32_t duration_ms = 35U) {
  const uint32_t now = millis();
  const uint32_t target = now + duration_ms;
  __asm volatile("cpsid i" ::: "memory");
  if (g_led_pulse_until_ms == 0U ||
      static_cast<int32_t>(target - g_led_pulse_until_ms) > 0) {
    g_led_pulse_until_ms = target;
  }
  __asm volatile("cpsie i" ::: "memory");
}

void ledUpdate(uint32_t now) {
  uint32_t pulse_until = 0U;
  __asm volatile("cpsid i" ::: "memory");
  pulse_until = g_led_pulse_until_ms;
  if (pulse_until != 0U && static_cast<int32_t>(now - pulse_until) >= 0) {
    g_led_pulse_until_ms = 0U;
    pulse_until = 0U;
  }
  __asm volatile("cpsie i" ::: "memory");

  if (pulse_until != 0U) {
    ledSet(true);
    return;
  }

  ledSet(g_host_polled);
}

uint16_t readDevId() {
  const uint32_t raw = *reinterpret_cast<const volatile uint32_t *>(kDbgIdcodeAdr);
  return static_cast<uint16_t>(raw & 0x0FFFU);
}

ChipType classifyChip(uint16_t dev_id) {
  if (dev_id == 0x0431U) return ChipType::F411;
  if (dev_id == 0x0423U || dev_id == 0x0433U) return ChipType::F401;
  return ChipType::Unknown;
}

uint16_t detectFlashKb(ChipType chip) {
  const uint16_t kb = *reinterpret_cast<const volatile uint16_t *>(kFlashSizeAdr);
  if (kb > 0U && kb <= 2048U) return kb;
  return (chip == ChipType::F411) ? 512U : 256U;
}

const char *chipName(ChipType chip) {
  if (chip == ChipType::F411) return "F411";
  if (chip == ChipType::F401) return "F401";
  return "F4xx";
}

bool waitFlagSet(volatile uint32_t *reg, uint32_t mask, uint32_t timeout) {
  while (((*reg & mask) == 0U) && (timeout > 0U)) --timeout;
  return ((*reg & mask) != 0U);
}

bool waitFlagClear(volatile uint32_t *reg, uint32_t mask, uint32_t timeout) {
  while (((*reg & mask) != 0U) && (timeout > 0U)) --timeout;
  return ((*reg & mask) == 0U);
}

bool clockInitHse25To48Mhz(DiagInfo &info) {
  flash()->ACR = (1U << 0U) | (1U << 8U) | (1U << 9U) | (1U << 10U);

  rcc()->CR |= (1U << 16U);
  if (!waitFlagSet(&rcc()->CR, (1U << 17U), kClockTimeout)) {
    info.src_mhz = 16U;
    info.from_hsi = true;
    return false;
  }

  const uint32_t pllp_bits = ((kPllPDiv / 2U) - 1U) & 3U;

  rcc()->CR &= ~(1U << 24U);
  waitFlagClear(&rcc()->CR, (1U << 25U), kClockTimeout);

  rcc()->PLLCFGR = (kPllM << 0U) | (kPllN << 6U) | (pllp_bits << 16U) |
                   (1U << 22U) | (kPllQ << 24U);

  rcc()->CR |= (1U << 24U);
  if (!waitFlagSet(&rcc()->CR, (1U << 25U), kClockTimeout)) {
    info.src_mhz = 16U;
    info.from_hsi = true;
    return false;
  }

  uint32_t cfgr = rcc()->CFGR;
  cfgr &= ~((0xFU << 4U) | (0x7U << 10U) | (0x7U << 13U) | 0x3U);
  cfgr |= (0x4U << 10U) | 2U;
  rcc()->CFGR = cfgr;

  uint32_t sw_t = kClockTimeout;
  while ((((rcc()->CFGR >> 2U) & 3U) != 2U) && (sw_t > 0U)) --sw_t;
  if (((rcc()->CFGR >> 2U) & 3U) != 2U) {
    info.src_mhz = 16U;
    info.from_hsi = true;
    return false;
  }

  info.src_mhz = static_cast<uint16_t>(kHseMhz);
  info.from_hsi = false;
  return true;
}

void tickInit() {
  systick()->LOAD = (kSysClkHz / 1000U) - 1U;
  systick()->VAL = 0U;
  systick()->CTRL = (1U << 2U) | (1U << 1U) | (1U << 0U);
}

void flushRxFifo() {
  waitFlagSet(&usbG()->GRSTCTL, (1U << 31U), kClockTimeout);
  usbG()->GRSTCTL |= (1U << 4U);
  waitFlagClear(&usbG()->GRSTCTL, (1U << 4U), kClockTimeout);
}

void flushTxFifo(uint32_t fifo_num) {
  waitFlagSet(&usbG()->GRSTCTL, (1U << 31U), kClockTimeout);
  usbG()->GRSTCTL = (usbG()->GRSTCTL & ~(0x1FU << 6U)) | ((fifo_num & 0x1FU) << 6U) | (1U << 5U);
  waitFlagClear(&usbG()->GRSTCTL, (1U << 5U), kClockTimeout);
}

void armEp0Out() {
  UsbOutEpRegs *out0 = epOut(0U);
  out0->DOEPTSIZ = (3U << 29U) | (1U << 19U) | kUsbMps;
  out0->DOEPCTL = (out0->DOEPCTL & ~((1U << 21U) | 3U)) |
                  (1U << 15U) | (1U << 26U) | (1U << 31U);
}

void ep0InArmChunk(const uint8_t *buf, uint16_t len) {
  UsbInEpRegs *in0 = epIn(0U);
  in0->DIEPINT = (1U << 0U);
  in0->DIEPTSIZ = (1U << 19U) | len;
  in0->DIEPCTL = (in0->DIEPCTL & ~((1U << 21U) | 3U)) |
                 (1U << 15U) | (1U << 26U) | (1U << 31U);

  if (len > 0U && buf != nullptr) {
    volatile uint32_t *f = fifo(0U);
    const uint16_t words = static_cast<uint16_t>((len + 3U) / 4U);
    for (uint16_t i = 0U; i < words; ++i) {
      uint32_t w = 0U;
      const size_t off = static_cast<size_t>(i) * 4U;
      const size_t rem = (len > off) ? static_cast<size_t>(len - off) : 0U;
      const size_t n = (rem >= 4U) ? 4U : rem;
      if (n > 0U) copy(&w, buf + off, n);
      *f = w;
    }
  }
}

void sendNextEp0Chunk() {
  if (g_ep0_tx_ptr != nullptr && g_ep0_tx_rem > 0U) {
    const uint16_t chunk = (g_ep0_tx_rem > kUsbMps) ? kUsbMps : g_ep0_tx_rem;
    ep0InArmChunk(const_cast<const uint8_t *>(g_ep0_tx_ptr), chunk);
    g_ep0_tx_ptr = g_ep0_tx_ptr + chunk;
    g_ep0_tx_rem = static_cast<uint16_t>(g_ep0_tx_rem - chunk);
  } else if (g_ep0_need_zlp) {
    g_ep0_need_zlp = false;
    g_ep0_tx_ptr = nullptr;
    ep0InArmChunk(nullptr, 0U);
  } else {
    g_ep0_tx_ptr = nullptr;
    g_ep0_tx_rem = 0U;
  }
}

void ep0Send(const uint8_t *buf, uint16_t len, uint16_t req_len) {
  const uint16_t n = (len < req_len) ? len : req_len;
  g_ep0_tx_ptr = buf;
  g_ep0_tx_rem = n;
  g_ep0_need_zlp = (n > 0U) && ((n % kUsbMps) == 0U) && (n < req_len);
  sendNextEp0Chunk();
}

void ep0Ack() {
  g_ep0_tx_ptr = nullptr;
  g_ep0_tx_rem = 0U;
  g_ep0_need_zlp = false;
  ep0InArmChunk(nullptr, 0U);
}

void ep0Stall() {
  g_ep0_tx_ptr = nullptr;
  g_ep0_tx_rem = 0U;
  g_ep0_need_zlp = false;
  epIn(0U)->DIEPCTL |= (1U << 21U);
  armEp0Out();
}

void writeBulkFifo(uint8_t ep, const uint8_t *src, uint16_t len) {
  UsbInEpRegs *in = epIn(ep);
  const uint16_t pkt = (len == 0U) ? 1U : static_cast<uint16_t>((len + (kUsbMps - 1U)) / kUsbMps);
  in->DIEPTSIZ = (static_cast<uint32_t>(pkt) << 19U) | len;
  in->DIEPCTL = (in->DIEPCTL & ~(1U << 21U)) | (1U << 26U) | (1U << 31U);

  volatile uint32_t *f = fifo(ep);
  const uint16_t words = static_cast<uint16_t>((len + 3U) / 4U);
  for (uint16_t i = 0U; i < words; ++i) {
    uint32_t w = 0U;
    if (src != nullptr) {
      const size_t off = static_cast<size_t>(i) * 4U;
      const size_t rem = (len > off) ? static_cast<size_t>(len - off) : 0U;
      const size_t n = (rem >= 4U) ? 4U : rem;
      if (n > 0U) copy(&w, src + off, n);
    }
    *f = w;
  }
}

void readFifo(uint8_t *dst, uint16_t len) {
  volatile uint32_t *f = fifo(0U);
  const uint16_t words = static_cast<uint16_t>((len + 3U) / 4U);
  uint16_t off = 0U;
  for (uint16_t i = 0U; i < words; ++i) {
    const uint32_t w = *f;
    const uint16_t rem = static_cast<uint16_t>(len - off);
    const uint16_t n = (rem >= 4U) ? 4U : rem;
    if (dst != nullptr && n > 0U) copy(dst + off, &w, n);
    off = static_cast<uint16_t>(off + n);
  }
}

void armEp1Out() {
  UsbOutEpRegs *out1 = epOut(1U);
  out1->DOEPTSIZ = (1U << 19U) | kUsbMps;
  out1->DOEPCTL = (1U << 31U) | (1U << 26U) | (1U << 15U) | (2U << 18U) | kUsbMps;
}

void setupEndpointsAndFifo() {
  g_configured = false;
  g_dtr_open = false;
  g_tx_busy = false;
  g_has_addr = false;
  g_addr = 0U;
  g_set_lc = false;
  g_lc_rx_len = 0U;
  g_ep0_tx_ptr = nullptr;
  g_ep0_tx_rem = 0U;
  g_ep0_need_zlp = false;
  g_cmd_pos = 0U;
  g_cmd_ready = false;
  g_lc = {115200U, 0U, 0U, 8U};
  usbD()->DCFG &= ~(0x7FU << 4U);
  usbD()->DCTL &= ~(1U << 1U);

  flushRxFifo();
  flushTxFifo(0x10U);

  epIn(0U)->DIEPINT = 0xFFU;
  epIn(1U)->DIEPINT = 0xFFU;
  epIn(2U)->DIEPINT = 0xFFU;
  epIn(1U)->DIEPTSIZ = 0U;
  epIn(2U)->DIEPTSIZ = 0U;
  epOut(0U)->DOEPINT = 0xFFU;
  epOut(1U)->DOEPINT = 0xFFU;

  // Всего в USB_OTG_FS F401/F411 доступно 320 слов (1280 байт):
  // RX = 128 слов, TX0 (EP0) = 64 слова, TX1 (EP1 Bulk) = 64 слова, TX2 (EP2 Int) = 64 слова
  usbG()->GRXFSIZ = 128U;
  usbG()->DIEPTXF0 = (64U << 16U) | 128U;
  usbG()->DIEPTXF[0U] = (64U << 16U) | 192U;
  usbG()->DIEPTXF[1U] = (64U << 16U) | 256U;

  usbD()->DAINTMSK = (1U << 0U) | (1U << 1U) | (1U << 2U) | (1U << 16U) | (1U << 17U);
  usbD()->DOEPMSK = (1U << 0U) | (1U << 3U);
  usbD()->DIEPMSK = (1U << 0U);
  armEp0Out();
}

void handleSetup(const SetupPkt &p) {
  g_host_polled = true;
  if (p.bRequest == 0x00U) {
    return ep0Send(kZeroStatus, sizeof(kZeroStatus), p.wLength);
  } else if (p.bRequest == 0x01U || p.bRequest == 0x03U) {
    return ep0Ack();
  } else if (p.bRequest == 0x06U) {
    const uint8_t t = static_cast<uint8_t>(p.wValue >> 8U);
    if (t == 0x01U) return ep0Send(kDevDesc, sizeof(kDevDesc), p.wLength);
    if (t == 0x02U) return ep0Send(kCfgDesc, sizeof(kCfgDesc), p.wLength);
    if (t == 0x03U) {
      return ep0Send((p.wValue & 0xFFU) == 0U ? kLangDesc : kProdDesc,
                     (p.wValue & 0xFFU) == 0U ? sizeof(kLangDesc) : sizeof(kProdDesc),
                     p.wLength);
    }
  } else if (p.bRequest == 0x05U) {
    g_addr = static_cast<uint8_t>(p.wValue & 0x7FU);
    g_has_addr = true;
    return ep0Ack();
  } else if (p.bRequest == 0x09U) {
    const bool active_cfg = ((p.wValue & 0xFFU) != 0U);
    g_tx_busy = false;
    if (active_cfg) {
      epIn(1U)->DIEPCTL = (1U << 15U) | (1U << 28U) | (2U << 18U) | (1U << 22U) | kUsbMps;
      epIn(2U)->DIEPCTL = (1U << 15U) | (1U << 28U) | (3U << 18U) | (2U << 22U) | kUsbMps;
      armEp1Out();
      g_configured = true;
      triggerLedPulse(80U);
    } else {
      g_configured = false;
      g_dtr_open = false;
    }
    return ep0Ack();
  } else if (p.bRequest == 0x0AU) {
    return ep0Send(kZeroAlt, sizeof(kZeroAlt), p.wLength);
  } else if (p.bRequest == 0x0BU) {
    return ep0Ack();
  } else if (p.bRequest == 0x20U) {
    g_ep0_tx_ptr = nullptr;
    g_ep0_tx_rem = 0U;
    g_ep0_need_zlp = false;
    g_set_lc = true;
    g_lc_rx_len = 0U;
    armEp0Out();
    return;
  } else if (p.bRequest == 0x21U) {
    return ep0Send(reinterpret_cast<const uint8_t *>(&g_lc), sizeof(g_lc), p.wLength);
  } else if (p.bRequest == 0x22U) {
    g_dtr_open = ((p.wValue & 0x0001U) != 0U);
    if (g_dtr_open) triggerLedPulse(80U);
    return ep0Ack();
  }
  ep0Stall();
}

void configureUsbPhy() {
  // PWRDWN (1<<16) = Transceiver active, NOVBUSSENS (1<<21) = VBUS sensing disabled (BlackPill PA9 free)
  usbG()->GCCFG = (usbG()->GCCFG & ~((1U << 18U) | (1U << 19U))) | (1U << 16U) | (1U << 21U);
  // BVALOEN (1<<6) + BVALOVAL (1<<7): принудительно валидная сессия B-device при отключённом PA9
  usbG()->GOTGCTL |= (1U << 6U) | (1U << 7U);
}

void usbInit() {
  // PA11 (DM), PA12 (DP) -> AF10 (OTG_FS), Very High Speed
  rcc()->AHB1ENR |= (1U << 0U);
  gpioA()->MODER = (gpioA()->MODER & ~((3U << 22U) | (3U << 24U))) | ((2U << 22U) | (2U << 24U));
  gpioA()->OSPEEDR |= (3U << 22U) | (3U << 24U);
  gpioA()->AFR[1U] = (gpioA()->AFR[1U] & ~((0xFU << 12U) | (0xFU << 16U))) |
                     ((10U << 12U) | (10U << 16U));

  // Тактирование USB OTG FS
  rcc()->AHB2ENR |= (1U << 7U);
  spinWait(100000U);

  // PHYSEL (бит 6) + Core Soft Reset (CSRST, бит 0) по последовательности USB_CoreInit в LL_USB
  usbG()->GUSBCFG |= (1U << 6U);
  waitFlagSet(&usbG()->GRSTCTL, (1U << 31U), kClockTimeout);
  usbG()->GRSTCTL |= (1U << 0U);
  waitFlagClear(&usbG()->GRSTCTL, (1U << 0U), kClockTimeout);
  spinWait(100000U);

  // FDMOD (бит 30) = Force Device Mode, PHYSEL (бит 6) = 1, FHMOD (бит 29) = 0, TRDT = 6 (биты [13:10])
  usbG()->GUSBCFG = (usbG()->GUSBCFG & ~((1U << 29U) | (0xFU << 10U))) |
                    (1U << 30U) | (1U << 6U) | (kUsbTrdt << 10U);
  spinWait(1200000U);

  configureUsbPhy();
  spinWait(300000U);

  // Full Speed (DSPD = 3), NZLSOHSK (бит 2 = 1)
  usbD()->DCFG = (usbD()->DCFG & ~3U) | 3U | (1U << 2U);
  // Soft Disconnect (SDIS, бит 1) перед инициализацией
  usbD()->DCTL |= (1U << 1U);
  spinWait(300000U);
  setupEndpointsAndFifo();

  usbG()->GINTSTS = 0xFFFFFFFFU;
  // USBRST (1<<12), ENUMDNE (1<<13), RXFLVL (1<<4), IEPINT (1<<18), OEPINT (1<<19)
  usbG()->GINTMSK = (1U << 12U) | (1U << 13U) | (1U << 4U) | (1U << 18U) | (1U << 19U);
  usbG()->GAHBCFG |= (1U << 0U);

  nvic()->ICPR[kOtgFsIrqn >> 5U] = (1U << (kOtgFsIrqn & 31U));
  nvic()->IP[kOtgFsIrqn] = (5U << 4U);
  nvic()->ISER[kOtgFsIrqn >> 5U] = (1U << (kOtgFsIrqn & 31U));

  // Подключаем подтяжку D+ (снимаем SDIS)
  usbD()->DCTL &= ~(1U << 1U);
}

bool cdcSend(const char *s) {
  if (!g_configured || !g_dtr_open || g_tx_busy) return false;
  size_t n = 0U;
  while (s[n] != '\0') ++n;
  // До 63 байт (меньше 64), чтобы не требовался ZLP после полного 64-байтного пакета
  if (n == 0U || n >= kUsbMps) return false;

  __asm volatile("cpsid i" ::: "memory");
  if (!g_configured || !g_dtr_open || g_tx_busy) {
    __asm volatile("cpsie i" ::: "memory");
    return false;
  }
  g_tx_busy = true;
  copy(g_tx_buf, s, n);
  writeBulkFifo(1U, g_tx_buf, static_cast<uint16_t>(n));
  __asm volatile("cpsie i" ::: "memory");
  triggerLedPulse(25U);
  return true;
}

void ingestRxBytes(const uint8_t *data, uint16_t len) {
  for (uint16_t i = 0U; i < len; ++i) {
    const char ch = static_cast<char>(data[i]);
    if (ch == '\r' || ch == '\n') {
      if (g_cmd_pos > 0U && !g_cmd_ready) {
        g_cmd_line[g_cmd_pos] = '\0';
        copy(g_cmd_copy, g_cmd_line, g_cmd_pos + 1U);
        g_cmd_ready = true;
      }
      g_cmd_pos = 0U;
    } else if (g_cmd_pos + 1U < sizeof(g_cmd_line)) {
      g_cmd_line[g_cmd_pos++] = ch;
    } else {
      g_cmd_pos = 0U;
    }
  }
}

}  // namespace

extern "C" void SystemInit(void) {
  scb()->CPACR |= (0xFU << 20U);
  scb()->VTOR = kFlashBase;
}

extern "C" void HardFault_Handler(void) {
  ledInit();
  while (1) {
    blinkOnce(750000U);
  }
}

extern "C" void SysTick_Handler(void) { ++g_ms; }

extern "C" void OTG_FS_IRQHandler(void) {
  const uint32_t st = usbG()->GINTSTS & usbG()->GINTMSK;

  if (st & (1U << 12U)) {
    usbG()->GINTSTS = (1U << 12U);
    g_host_polled = true;
    setupEndpointsAndFifo();
  }
  if (st & (1U << 13U)) {
    usbG()->GINTSTS = (1U << 13U);
    g_set_lc = false;
    g_lc_rx_len = 0U;
    epIn(0U)->DIEPCTL &= ~3U;
    armEp0Out();
  }
  if (st & (1U << 4U)) {
    g_host_polled = true;
    const uint32_t rx = usbG()->GRXSTSP;
    const uint8_t ep = static_cast<uint8_t>(rx & 0x0FU);
    const uint16_t cnt = static_cast<uint16_t>((rx >> 4U) & 0x7FFU);
    const uint8_t pkt = static_cast<uint8_t>((rx >> 17U) & 0x0FU);
    if (pkt == 6U) {
      readFifo(g_ep0_buf, cnt > kUsbMps ? kUsbMps : cnt);
    } else if (pkt == 2U && ep == 0U) {
      const uint16_t n = cnt > kUsbMps ? kUsbMps : cnt;
      readFifo(g_ep0_buf, n);
      if (g_set_lc && g_lc_rx_len < sizeof(LineCoding)) {
        const uint16_t space = static_cast<uint16_t>(sizeof(LineCoding) - g_lc_rx_len);
        const uint16_t take = (n < space) ? n : space;
        copy(reinterpret_cast<uint8_t *>(&g_lc) + g_lc_rx_len, g_ep0_buf, take);
        g_lc_rx_len = static_cast<uint16_t>(g_lc_rx_len + take);
      }
    } else if (pkt == 2U && ep == 1U) {
      const uint16_t n = cnt > kUsbMps ? kUsbMps : cnt;
      readFifo(g_rx_buf, n);
      ingestRxBytes(g_rx_buf, n);
      triggerLedPulse(30U);
    } else if (pkt == 2U && cnt > 0U) {
      readFifo(nullptr, cnt);
    }
  }
  if (st & (1U << 19U)) {
    const uint32_t da = usbD()->DAINT & usbD()->DAINTMSK;
    const uint32_t oep_msk = usbD()->DOEPMSK | (1U << 3U);
    if (da & (1U << 16U)) {
      UsbOutEpRegs *o0 = epOut(0U);
      const uint32_t f = o0->DOEPINT & oep_msk;
      if (f & (1U << 3U)) {
        o0->DOEPINT = (1U << 3U) | (1U << 0U);
        g_has_addr = false;
        g_ep0_tx_ptr = nullptr;
        g_ep0_tx_rem = 0U;
        g_ep0_need_zlp = false;
        SetupPkt p{};
        copy(&p, g_ep0_buf, sizeof(p));
        handleSetup(p);
      } else if (f & (1U << 0U)) {
        o0->DOEPINT = (1U << 0U);
        if (g_set_lc) {
          g_set_lc = false;
          g_lc_rx_len = 0U;
          ep0Ack();
        } else {
          armEp0Out();
        }
      }
    }
    if (da & (1U << 17U)) {
      UsbOutEpRegs *o1 = epOut(1U);
      const uint32_t f = o1->DOEPINT & oep_msk;
      if (f & (1U << 0U)) o1->DOEPINT = (1U << 0U);
      armEp1Out();
    }
  }
  if (st & (1U << 18U)) {
    const uint32_t da = usbD()->DAINT & usbD()->DAINTMSK;
    const uint32_t iep_msk = usbD()->DIEPMSK;
    if (da & (1U << 0U)) {
      UsbInEpRegs *i0 = epIn(0U);
      const uint32_t f = i0->DIEPINT & iep_msk;
      if (f & (1U << 0U)) {
        i0->DIEPINT = (1U << 0U);
        ++g_ep0_in_xfrc_cnt;
        if (g_has_addr) {
          usbD()->DCFG = (usbD()->DCFG & ~(0x7FU << 4U)) |
                         (static_cast<uint32_t>(g_addr) << 4U);
          g_has_addr = false;
          armEp0Out();
        } else if (g_ep0_tx_rem > 0U || g_ep0_need_zlp) {
          sendNextEp0Chunk();
        } else {
          armEp0Out();
        }
      }
    }
    if (da & (1U << 1U)) {
      UsbInEpRegs *i1 = epIn(1U);
      const uint32_t f = i1->DIEPINT & iep_msk;
      if (f & (1U << 0U)) {
        i1->DIEPINT = (1U << 0U);
        g_tx_busy = false;
        triggerLedPulse(25U);
      }
    }
    if (da & (1U << 2U)) {
      UsbInEpRegs *i2 = epIn(2U);
      const uint32_t f = i2->DIEPINT & iep_msk;
      if (f & (1U << 0U)) i2->DIEPINT = (1U << 0U);
    }
  }
}

extern "C" int _close(int) { return -1; }
extern "C" int _lseek(int, int, int) { return 0; }
extern "C" int _read(int, char *, int) { return 0; }
extern "C" int _write(int, char *, int n) { return n; }

int main(void) {
  DiagInfo info{ChipType::Unknown, 0U, 0U, 16U, true};

  ledInit();
  blinkStep(1U, kStepSpin16M);

  info.dev_id = readDevId();
  info.chip = classifyChip(info.dev_id);
  info.flash_kb = detectFlashKb(info.chip);
  blinkStep(2U, kStepSpin16M);

  if (!clockInitHse25To48Mhz(info)) {
    haltOnInternalClockOnly();
  }
  blinkStep(3U, kStepSpin48M);

  tickInit();
  blinkStep(4U, kStepSpin48M);

  usbInit();
  blinkStep(5U, kStepSpin48M);

  char msg[kUsbMps] = {0};
  size_t pos = 0U;
  appendStr(msg, pos, sizeof(msg), "CHIP: ");
  appendStr(msg, pos, sizeof(msg), chipName(info.chip));
  appendStr(msg, pos, sizeof(msg), "(");
  appendHex16(msg, pos, sizeof(msg), info.dev_id);
  appendStr(msg, pos, sizeof(msg), ") | FL:");
  appendUint(msg, pos, sizeof(msg), info.flash_kb);
  appendStr(msg, pos, sizeof(msg), "K | ");
  appendUint(msg, pos, sizeof(msg), info.src_mhz);
  appendStr(msg, pos, sizeof(msg), "M->48M\r\n");

  uint32_t last_tx = millis();

  while (1) {
    const uint32_t now = millis();
    ledUpdate(now);

    const bool can_cdc = g_configured && g_dtr_open;

    if (can_cdc && g_cmd_ready && !g_tx_busy) {
      char cmd[kUsbMps];
      __asm volatile("cpsid i" ::: "memory");
      copy(cmd, g_cmd_copy, sizeof(cmd));
      g_cmd_ready = false;
      __asm volatile("cpsie i" ::: "memory");

      if (strEq(cmd, "stop")) {
        g_mon_enabled = false;
        if (cdcSend("OK: mon stopped\r\n")) last_tx = now;
      } else if (strEq(cmd, "mon")) {
        g_mon_enabled = true;
        if (cdcSend("OK: mon started\r\n")) last_tx = now;
      } else if (strEq(cmd, "ping")) {
        if (cdcSend("PONG\r\n")) last_tx = now;
      } else {
        char resp[kUsbMps] = {0};
        size_t rpos = 0U;
        appendStr(resp, rpos, sizeof(resp), "RX: ");
        appendStr(resp, rpos, sizeof(resp), cmd);
        appendStr(resp, rpos, sizeof(resp), "\r\n");
        if (cdcSend(resp)) last_tx = now;
      }
    }

    if (can_cdc && g_mon_enabled && !g_tx_busy && ((now - last_tx) >= kHelloPeriodMs)) {
      if (cdcSend(msg)) last_tx = now;
    }
  }
}
