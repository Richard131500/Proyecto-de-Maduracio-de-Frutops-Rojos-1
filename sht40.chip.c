#include "wokwi-api.h"
#include <stdlib.h>
#include <stdint.h>

typedef struct {
  uint32_t temp_attr;
  uint32_t hum_attr;
  uint8_t buf[6];
  uint8_t idx;
} chip_state_t;

static uint8_t crc8(const uint8_t *data, int len) {
  uint8_t crc = 0xFF;
  for (int j = 0; j < len; j++) {
    crc ^= data[j];
    for (int i = 0; i < 8; i++) {
      crc = (crc & 0x80) ? (uint8_t)((crc << 1) ^ 0x31) : (uint8_t)(crc << 1);
    }
  }
  return crc;
}

static bool on_i2c_connect(void *user_data, uint32_t address, bool read) {
  chip_state_t *chip = (chip_state_t *)user_data;
  if (read) chip->idx = 0;
  return true;
}

static uint8_t on_i2c_read(void *user_data) {
  chip_state_t *chip = (chip_state_t *)user_data;
  if (chip->idx < 6) return chip->buf[chip->idx++];
  return 0xFF;
}

static bool on_i2c_write(void *user_data, uint8_t data) {
  chip_state_t *chip = (chip_state_t *)user_data;

  if (data == 0x89) {
    uint8_t s1[2] = {0x12, 0x34};
    uint8_t s2[2] = {0x56, 0x78};
    chip->buf[0] = s1[0]; chip->buf[1] = s1[1]; chip->buf[2] = crc8(s1, 2);
    chip->buf[3] = s2[0]; chip->buf[4] = s2[1]; chip->buf[5] = crc8(s2, 2);
    chip->idx = 0;
  } else if (data == 0xFD || data == 0xF6 || data == 0xE0 ||
             data == 0x39 || data == 0x32 || data == 0x2F ||
             data == 0x24 || data == 0x1E || data == 0x15) {
    float t = attr_read_float(chip->temp_attr);
    float rh = attr_read_float(chip->hum_attr);
    uint16_t raw_t  = (uint16_t)(((t + 45.0f) * 65535.0f) / 175.0f);
    uint16_t raw_rh = (uint16_t)(((rh + 6.0f) * 65535.0f) / 125.0f);

    uint8_t tb[2] = {(uint8_t)(raw_t >> 8), (uint8_t)(raw_t & 0xFF)};
    uint8_t hb[2] = {(uint8_t)(raw_rh >> 8), (uint8_t)(raw_rh & 0xFF)};

    chip->buf[0] = tb[0]; chip->buf[1] = tb[1]; chip->buf[2] = crc8(tb, 2);
    chip->buf[3] = hb[0]; chip->buf[4] = hb[1]; chip->buf[5] = crc8(hb, 2);
    chip->idx = 0;
  }
  return true;
}

void chip_init(void) {
  chip_state_t *chip = malloc(sizeof(chip_state_t));
  chip->temp_attr = attr_init_float("temperature", 18.0f);
  chip->hum_attr  = attr_init_float("humidity", 85.0f);
  chip->idx = 0;

  const i2c_config_t i2c_config = {
    .user_data = chip,
    .address = 0x44,
    .scl = pin_init("SCL", INPUT),
    .sda = pin_init("SDA", INPUT),
    .connect = on_i2c_connect,
    .read = on_i2c_read,
    .write = on_i2c_write,
  };
  i2c_init(&i2c_config);
}