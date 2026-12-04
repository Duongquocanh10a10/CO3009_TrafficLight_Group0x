#include "dht20.h"

extern I2C_HandleTypeDef hi2c1;

/* Non-blocking 2-phase state machine so I2C never stalls the cooperative scheduler */
static uint8_t dht_phase = 0;

static uint8_t dht20_calc_crc8(const uint8_t *buf, uint8_t len) {
    uint8_t crc = 0xFF;
    for (uint8_t i = 0; i < len; i++) {
        crc ^= buf[i];
        for (uint8_t b = 0; b < 8; b++) {
            crc = (crc & 0x80) ? (uint8_t)((crc << 1) ^ 0x31) : (uint8_t)(crc << 1);
        }
    }
    return crc;
}

void dht20_init(void) {
    dht_phase = 0;
}

void dht20_read(void) {
    dht20_read_task();
}

void dht20_read_task(void) {
    if (dht_phase == 0) {
        /* Phase 0: Send measurement trigger command (0xAC, 0x33, 0x00) */
        uint8_t cmd[3] = {0xAC, 0x33, 0x00};
        HAL_I2C_Master_Transmit(&hi2c1, DHT20_I2C_ADDR, cmd, 3, 20);
        dht_phase = 1;
    } else {
        /* Phase 1: Read 7-byte measurement frame, verify busy bit & CRC-8 */
        uint8_t data[7] = {0};
        if (HAL_I2C_Master_Receive(&hi2c1, DHT20_I2C_ADDR, data, 7, 20) == HAL_OK) {
            if ((data[0] & 0x80) == 0x00 && dht20_calc_crc8(data, 6) == data[6]) {
                uint32_t raw_humi = ((uint32_t)data[1] << 12) |
                                    ((uint32_t)data[2] << 4)  |
                                    ((uint32_t)(data[3] >> 4) & 0x0F);

                uint32_t raw_temp = (((uint32_t)data[3] & 0x0F) << 16) |
                                    ((uint32_t)data[4] << 8)  |
                                    ((uint32_t)data[5]);

                env_humidity    = ((float)raw_humi * 100.0f) / 1048576.0f;
                env_temperature = (((float)raw_temp * 200.0f) / 1048576.0f) - 50.0f;
            }
        }
        dht_phase = 0;
    }
}
