#include "sensor.h"
#include "config.h"
#include <OneWire.h>
#include <DallasTemperature.h>

namespace {
// DS18B20 12 bit can toi da 750 ms de chuyen doi nhiet do (datasheet: tCONV)
constexpr uint32_t TEMP_CONVERSION_MS = 750U;
// Khi khong thay cam bien: chi do tim lai moi 1 s (ds.begin() quet bus OneWire, ton thoi gian)
constexpr uint32_t TEMP_RETRY_MS = 1000U;
// Loc trung binh 16 mau de giam nhieu ADC
constexpr uint8_t ADC_SAMPLES = 16U;
constexpr uint8_t DS_RESOLUTION_BITS = 12U;

OneWire oneWire(TEMP_PIN);
DallasTemperature ds(&oneWire);

float cachedTempC = DEVICE_DISCONNECTED_C;
uint32_t lastRequestMs = 0U;
uint32_t lastRetryMs = 0U;
bool conversionPending = false;

// Doc mot lan co cho chi khi khoi dong (blockingRead = true) de co gia tri that ngay tu khung dau tien,
// sau do chuyen sang che do khong cho (non-blocking) de khong lam treo loop() / watchdog.
void startSensor(uint32_t now, bool blockingRead) {
  ds.setResolution(DS_RESOLUTION_BITS);
  if (blockingRead) {
    ds.setWaitForConversion(true);
    (void)ds.requestTemperatures();
    cachedTempC = ds.getTempCByIndex(0U);
  }
  ds.setWaitForConversion(false);
  (void)ds.requestTemperatures();
  lastRequestMs = now;
  conversionPending = true;
}
} // namespace

namespace Sensor {
bool begin() {
  analogReadResolution(12); // Do phan giai ADC 12 bit (0-4095)
  // 11 dB: ESP32 doc tuyen tinh khoang 150-2450 mV (khong phai toi 3.3 V); hieu chuan bang DMM
  analogSetPinAttenuation(VOLTAGE_ADC_PIN, ADC_11db);
  pinMode(VOLTAGE_ADC_PIN, INPUT);

  ds.begin();
  const bool found = (ds.getDeviceCount() > 0U);
  if (found) {
    startSensor(millis(), true);
  } else {
    lastRetryMs = millis();
  }
  return found;
}

// Tra ve nhiet do gan nhat (do C), khong chan CPU
float readTemperatureC() {
  const uint32_t now = millis();
  if (!conversionPending) {
    if ((now - lastRetryMs) >= TEMP_RETRY_MS) {
      lastRetryMs = now;
      ds.begin(); // thu tim lai cam bien neu luc khoi dong chua co
      if (ds.getDeviceCount() > 0U) {
        startSensor(now, false); // khong cho trong loop() de tranh kich hoat watchdog 1 s
      }
    }
  } else if ((now - lastRequestMs) >= TEMP_CONVERSION_MS) {
    cachedTempC = ds.getTempCByIndex(0U); // Du 750 ms -> doc ket qua
    (void)ds.requestTemperatures();       // Yeu cau do lan tiep theo
    lastRequestMs = now;
  } else {
    // dang chuyen doi: dung gia tri cache
  }
  return cachedTempC;
}

// Doc dien ap dau vao (V) sau cau chia ap
float readVoltageV() {
  uint32_t sumMv = 0U;
  for (uint8_t i = 0U; i < ADC_SAMPLES; ++i) {
    sumMv += analogReadMilliVolts(VOLTAGE_ADC_PIN);
  }
  // MISRA 10.4: ep tat ca toan hang ve float truoc khi chia
  const float avgMv = static_cast<float>(sumMv) / static_cast<float>(ADC_SAMPLES);
  return (avgMv / 1000.0f) * VOLTAGE_DIVIDER_RATIO;
}
} // namespace Sensor
