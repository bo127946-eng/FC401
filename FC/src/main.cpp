#include <Arduino.h>

#if defined(USE_TINYUSB) || defined(CFG_TUSB_MCU)
#include <Adafruit_TinyUSB.h>
#include "tusb.h"
#endif

#define XFIRE_DEVICE_NAME   "XFire"
#define XFIRE_MANUFACTURER  "XFire"
#define XFIRE_EP_SIZE       64

// На Black Pill встроенный LED на PC13: LOW = горит, HIGH = выключен
static constexpr uint8_t LED_PIN = PC13;

static inline void ledOn() {
    digitalWrite(LED_PIN, LOW);
}

static inline void ledOff() {
    digitalWrite(LED_PIN, HIGH);
}

// Custom HID Report Descriptor: 64 байта IN и 64 байта OUT, без Report ID
static const uint8_t xfire_hid_report_desc[] = {
    0x06, 0x00, 0xFF,       // Usage Page (Vendor Defined 0xFF00)
    0x09, 0x01,             // Usage (0x01)
    0xA1, 0x01,             // Collection (Application)

    // IN Report: 64 байта (Device -> Host)
    0x09, 0x02,             //   Usage (0x02)
    0x15, 0x00,             //   Logical Minimum (0)
    0x26, 0xFF, 0x00,       //   Logical Maximum (255)
    0x75, 0x08,             //   Report Size (8 bits)
    0x95, XFIRE_EP_SIZE,    //   Report Count (64 bytes)
    0x81, 0x02,             //   Input (Data, Var, Abs)

    // OUT Report: 64 байта (Host -> Device)
    0x09, 0x03,             //   Usage (0x03)
    0x15, 0x00,             //   Logical Minimum (0)
    0x26, 0xFF, 0x00,       //   Logical Maximum (255)
    0x75, 0x08,             //   Report Size (8 bits)
    0x95, XFIRE_EP_SIZE,    //   Report Count (64 bytes)
    0x91, 0x02,             //   Output (Data, Var, Abs)

    0xC0                    // End Collection
};

#if defined(USE_TINYUSB) || defined(CFG_TUSB_MCU)
static Adafruit_USBD_HID xfireHid;
#endif

static uint8_t rxBuf[XFIRE_EP_SIZE] = {0};
static uint8_t txBuf[XFIRE_EP_SIZE] = {0};
static volatile bool hasNewRxData = false;
static uint32_t packetCounter = 0;

static bool isHostMounted() {
#if defined(USE_TINYUSB) || defined(CFG_TUSB_MCU)
    return TinyUSBDevice.mounted() || tud_mounted();
#else
    return false;
#endif
}

static void storeRxPacket(const uint8_t* buffer, uint16_t bufsize) {
    if (buffer == nullptr || bufsize == 0) {
        return;
    }
    size_t copyLen = (bufsize < XFIRE_EP_SIZE) ? bufsize : XFIRE_EP_SIZE;
    memset(rxBuf, 0, XFIRE_EP_SIZE);
    memcpy(rxBuf, buffer, copyLen);
    hasNewRxData = true;
}

static void buildResponsePacket(const uint8_t* inData, uint8_t* outData) {
    memset(outData, 0, XFIRE_EP_SIZE);

    outData[0] = 'X';
    outData[1] = 'F';
    outData[2] = static_cast<uint8_t>((packetCounter >> 24) & 0xFF);
    outData[3] = static_cast<uint8_t>((packetCounter >> 16) & 0xFF);
    outData[4] = static_cast<uint8_t>((packetCounter >> 8) & 0xFF);
    outData[5] = static_cast<uint8_t>(packetCounter & 0xFF);

    for (size_t i = 6; i < XFIRE_EP_SIZE; ++i) {
        outData[i] = static_cast<uint8_t>(inData[i] ^ 0x5A);
    }

    packetCounter++;
}

#if defined(USE_TINYUSB) || defined(CFG_TUSB_MCU)
// Приём OUT-пакета по Interrupt endpoint (основной путь для 64-байтных репортов)
extern "C" void tud_hid_report_received_cb(uint8_t instance, uint8_t report_id,
                                           uint8_t const* buffer, uint16_t bufsize) {
    (void)instance;
    (void)report_id;
    storeRxPacket(buffer, bufsize);
}

// Приём SET_REPORT по Control endpoint (если хост шлёт так)
extern "C" void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id,
                                      hid_report_type_t report_type,
                                      uint8_t const* buffer, uint16_t bufsize) {
    (void)instance;
    (void)report_id;
    (void)report_type;
    storeRxPacket(buffer, bufsize);
}

extern "C" uint16_t tud_hid_get_report_cb(uint8_t instance, uint8_t report_id,
                                          hid_report_type_t report_type,
                                          uint8_t* buffer, uint16_t reqlen) {
    (void)instance;
    (void)report_id;
    (void)report_type;

    if (buffer == nullptr || reqlen == 0) {
        return 0;
    }
    size_t copyLen = (reqlen < XFIRE_EP_SIZE) ? reqlen : XFIRE_EP_SIZE;
    memcpy(buffer, txBuf, copyLen);
    return static_cast<uint16_t>(copyLen);
}
#endif

void setup() {
    pinMode(LED_PIN, OUTPUT);

    // 1. 1 сек горит в самом начале
    ledOn();
    delay(1000);

    // 2. 1 сек тушим
    ledOff();
    delay(1000);

    // 3. Инициализация HID ("XFire")
#if defined(USE_TINYUSB) || defined(CFG_TUSB_MCU)
    TinyUSBDevice.setID(0x1209, 0xAF11);
    TinyUSBDevice.setManufacturerDescriptor(XFIRE_MANUFACTURER);
    TinyUSBDevice.setProductDescriptor(XFIRE_DEVICE_NAME);

    xfireHid.setReportDescriptor(xfire_hid_report_desc, sizeof(xfire_hid_report_desc));
    xfireHid.setBootProtocol(HID_ITF_PROTOCOL_NONE);
    xfireHid.setPollInterval(1);
    xfireHid.begin();

    if (TinyUSBDevice.mounted()) {
        TinyUSBDevice.detach();
        delay(10);
        TinyUSBDevice.attach();
    }
#endif
}

void loop() {
#if defined(USE_TINYUSB) || defined(CFG_TUSB_MCU)
#ifdef TINYUSB_NEED_POLLING_TASK
    TinyUSBDevice.task();
#endif

    // 4. Если телефон определил устройство — снова загорается светодиод
    if (isHostMounted()) {
        ledOn();
    } else {
        ledOff();
    }

    if (hasNewRxData) {
        noInterrupts();
        uint8_t localRx[XFIRE_EP_SIZE];
        memcpy(localRx, rxBuf, XFIRE_EP_SIZE);
        hasNewRxData = false;
        interrupts();

        buildResponsePacket(localRx, txBuf);

        if (tud_hid_ready()) {
            tud_hid_report(0, txBuf, XFIRE_EP_SIZE);
        }
    }
#endif
}
