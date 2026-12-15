#include "sensor.h"
#include "config.h"
#include <OneWire.h>
#include <DallasTemperature.h>

namespace {
// Can 750ms de chuyen doi nhiet do tu Anolog sand Digital
constexpr uint32_t TEMP_CONVERSION_MS = 750; // 12-bit DS18B20 conversion time
// Dung loc trung binh dong de giam nhieu
constexpr uint8_t ADC_SAMPLES = 16;

OneWire oneWire(TEMP_PIN);
DallasTemperature ds(&oneWire);

// Cac bien dung cho bo dem nhiet do de tranh viec doc nhiet do lien tuc
constexpr uint32_t SENSOR_RETRY_MS = 1000; // Chu ky do lai neu chua tim thay cam bien luc boot
float cachedTempC = DEVICE_DISCONNECTED_C;
uint32_t lastRequestMs = 0;
uint32_t lastRetryMs = 0;
bool conversionPending = false;
bool waitingFirstConversion = false;
} // namespace

namespace Sensor {
bool begin() {
  analogReadResolution(12); // Do phan giai ADC 12 bit (0-4095)
  analogSetPinAttenuation(VOLTAGE_ADC_PIN, ADC_11db); // Set attenuation cho pin ADC de doc duoc dien ap toi da 3.3V
  pinMode(VOLTAGE_ADC_PIN, INPUT);

  ds.begin();
  ds.setResolution(12);
  ds.setWaitForConversion(false); // Bat che do non-blocking

  const bool found = ds.getDeviceCount() > 0;
  if (found) {
    ds.requestTemperatures();
    lastRequestMs = millis();
    conversionPending = true;
    waitingFirstConversion = true;
  } else {
    lastRetryMs = millis();
  }
  return found;
}

// Doc nhiet do tu DS18B20, tra ve gia tri o do C
float readTemperatureC() {
  const uint32_t now = millis();
  if (!conversionPending) {
    // Do lai cam bien dinh ky 1s/lan thay vi moi 20ms de khong lam tre vong lap dien ap
    if (now - lastRetryMs >= SENSOR_RETRY_MS) {
      lastRetryMs = now;
      ds.begin();
      if (ds.getDeviceCount() > 0) {
        ds.setResolution(12);
        ds.setWaitForConversion(false);
        ds.requestTemperatures();
        lastRequestMs = now;
        conversionPending = true;
        waitingFirstConversion = true;
      }
    }
    return cachedTempC;
  }

  if (now - lastRequestMs >= TEMP_CONVERSION_MS) {
    cachedTempC = ds.getTempCByIndex(0); // Đã đủ 750ms -> Đọc kết quả
    waitingFirstConversion = false;
    ds.requestTemperatures();            // Yêu cầu đo luôn lần tiếp theo
    lastRequestMs = now;                 // Reset lại đồng hồ đếm
  }
  return cachedTempC;
}

bool isTemperatureReady() {
  return !waitingFirstConversion;
}

// Doc dien ap
float readVoltageV() {
  uint32_t sumMv = 0;
  for (uint8_t i = 0; i < ADC_SAMPLES; ++i) {
    sumMv += analogReadMilliVolts(VOLTAGE_ADC_PIN); // Doc 16 lan
  }
  const float avgMv = static_cast<float>(sumMv) / ADC_SAMPLES; // Tinh trung ibnh
  return (avgMv / 1000.0f) * VOLTAGE_DIVIDER_RATIO; // Chuyen doi sang V va nhan voi he so chia
}
} // namespace Sensor
