#include <Arduino.h>
#include "driver/twai.h"

#define CAN_TX GPIO_NUM_21
#define CAN_RX GPIO_NUM_22

/* ===== ECU DATA TABLE ===== */
struct ECUData {
  uint16_t rpm;
  uint8_t speed;
  uint8_t iat;
  uint8_t throttle;
  uint8_t load;
  uint8_t coolant;
  uint16_t maf;
  uint8_t fuel;
};

ECUData dataTable[] = {
  {2872, 56, 39, 50, 28, 92, 38, 99},
  {3064, 61, 41, 50, 31, 88, 40, 99},
  {3256, 63, 40, 49, 25, 87, 40, 98},
  {2936, 64, 36, 50, 30, 85, 40, 99},
  {3128, 55, 38, 49, 31, 91, 38, 98}
};

int currentRow = 0;
unsigned long lastUpdate = 0;

/* ===== SEND FUNCTIONS ===== */
static esp_err_t send_raw(uint32_t id, const uint8_t *d, uint8_t len) {
  twai_message_t tx = {};
  tx.identifier = id;
  tx.data_length_code = len > 8 ? 8 : len;
  memset(tx.data, 0x00, 8);
  memcpy(tx.data, d, tx.data_length_code);
  esp_err_t r = twai_transmit(&tx, pdMS_TO_TICKS(10));
  if (r == ESP_OK) {
    Serial.printf("TX OK id=0x%03X dlc=%u\n", id, tx.data_length_code);
  } else {
    Serial.printf("TX ERR id=0x%03X rc=%d\n", id, r);
  }
  return r;
}

static esp_err_t sendMode01(uint8_t pid, const uint8_t *data, uint8_t len) {
  uint8_t d[8] = { (uint8_t)(len + 2), 0x41, pid, 0,0,0,0,0 };
  if (len) memcpy(&d[3], data, len > 5 ? 5 : len);
  return send_raw(0x7E8, d, 8);
}

/* ===== SETUP ===== */
void setup() {
  Serial.begin(115200);
  delay(50);

  twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT(CAN_TX, CAN_RX, TWAI_MODE_NORMAL);
  twai_timing_config_t t = TWAI_TIMING_CONFIG_500KBITS();
  twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();

  esp_err_t r = twai_driver_install(&g, &t, &f);
  if (r != ESP_OK) {
    Serial.printf("TWAI driver install FAIL: %d\n", r);
    while (true) delay(1000);
  }
  r = twai_start();
  if (r != ESP_OK) {
    Serial.printf("TWAI start FAIL: %d\n", r);
    while (true) delay(1000);
  }

  Serial.println("ESP32 OBD-II ECU READY");
}

/* ===== HELPERS ===== */
static void print_rx(const twai_message_t &rx) {
  Serial.printf("RX id=0x%03X dlc=%u data=", rx.identifier, rx.data_length_code);
  for (int i = 0; i < rx.data_length_code; ++i) Serial.printf(" %02X", rx.data[i]);
  Serial.println();
}

/* ===== LOOP ===== */
void loop() {
  // Cập nhật dữ liệu mỗi giây
  if (millis() - lastUpdate >= 1000) {
    lastUpdate = millis();
    currentRow = (currentRow + 1) % (sizeof(dataTable) / sizeof(ECUData));
    Serial.print("Switching to row: ");
    Serial.println(currentRow);
  }

  twai_message_t rx;
  if (twai_receive(&rx, pdMS_TO_TICKS(100)) != ESP_OK) return; // nothing received this loop

  print_rx(rx);

  // bảo vệ: cần ít nhất 3 byte (len + mode + pid)
  if (rx.data_length_code < 3) return;

  // Lấy dữ liệu hiện tại
  ECUData currentData = dataTable[currentRow];

  uint8_t mode = rx.data[1];
  uint8_t pid  = rx.data[2];

  /* ===== MODE 01 ===== */
  // chấp nhận cả functional (0x7DF) và physical (0x7E0)
  if ((rx.identifier == 0x7DF || rx.identifier == 0x7E0) && mode == 0x01) {

    switch (pid) {

      case 0x00: { // Supported PIDs 01–20
        uint8_t d[4] = { 0xBE, 0x1F, 0xA8, 0x13 };
        sendMode01(pid, d, 4);
        break;
      }

      case 0x20: { // Supported PIDs 21–40
        uint8_t d[4] = { 0x80, 0x00, 0x00, 0x01 };
        sendMode01(pid, d, 4);
        break;
      }

      case 0x01: { // Monitor status
        uint8_t d[4] = { 0x00, 0x07, 0x65, 0x00 };
        sendMode01(pid, d, 4);
        break;
      }

      case 0x05: { // Coolant temp (động)
        uint8_t d[1] = { (uint8_t)(currentData.coolant + 40) };
        sendMode01(pid, d, 1);
        break;
      }

      case 0x0C: { // RPM (động)
        uint16_t rpm = currentData.rpm * 4;
        uint8_t d[2] = { (uint8_t)(rpm >> 8), (uint8_t)(rpm & 0xFF) };
        sendMode01(pid, d, 2);
        break;
      }

      case 0x0D: { // Speed (động)
        uint8_t d[1] = { currentData.speed };
        sendMode01(pid, d, 1);
        break;
      }

      case 0x0F: { // Intake Air Temp (động)
        uint8_t d[1] = { (uint8_t)(currentData.iat + 40) };
        sendMode01(pid, d, 1);
        break;
      }

      case 0x10: { // MAF (động)
        uint16_t maf = currentData.maf * 100;
        uint8_t d[2] = { (uint8_t)(maf >> 8), (uint8_t)(maf & 0xFF) };
        sendMode01(pid, d, 2);
        break;
      }

      case 0x2F: { // Fuel Level (động)
        uint8_t d[1] = { (uint8_t)(currentData.fuel * 255 / 100) };
        sendMode01(pid, d, 1);
        break;
      }

      case 0x11: { // Throttle (động)
        uint8_t d[1] = { (uint8_t)(currentData.throttle * 255 / 100) };
        sendMode01(pid, d, 1);
        break;
      }

      case 0x04: { // Engine Load (động)
        uint8_t d[1] = { (uint8_t)(currentData.load * 255 / 100) };
        sendMode01(pid, d, 1);
        break;
      }
    }
  }

  /* ===== MODE 03 (DTC) ===== */
  if ((rx.identifier == 0x7DF || rx.identifier == 0x7E0) && mode == 0x03) {
    uint8_t d[8] = {
      0x06, 0x43,
      0x03, 0x01, // P0301 
      0x04, 0x20, // P0420
      0x01, 0x75  // P0175
    };
    send_raw(0x7E8, d, 8);
  }

  /* ===== MODE 09 VIN ===== */
  if ((rx.identifier == 0x7DF || rx.identifier == 0x7E0) && mode == 0x09 && pid == 0x02) {
    const char vin[] = "1HGCM82633A004352";

    uint8_t f1[8] = { 0x10, 0x14, 0x49, 0x02, 0x01,
                      (uint8_t)vin[0], (uint8_t)vin[1], (uint8_t)vin[2] };
    uint8_t f2[8] = { 0x21,
                      (uint8_t)vin[3], (uint8_t)vin[4], (uint8_t)vin[5], (uint8_t)vin[6],
                      (uint8_t)vin[7], (uint8_t)vin[8], (uint8_t)vin[9] };
    uint8_t f3[8] = { 0x22,
                      (uint8_t)vin[10], (uint8_t)vin[11], (uint8_t)vin[12], (uint8_t)vin[13],
                      (uint8_t)vin[14], (uint8_t)vin[15], (uint8_t)vin[16] };

    // send with small delays to avoid overwhelming requester
    send_raw(0x7E8, f1, 8);
    delay(10);
    send_raw(0x7E8, f2, 8);
    delay(10);
    send_raw(0x7E8, f3, 8);
  }
}
