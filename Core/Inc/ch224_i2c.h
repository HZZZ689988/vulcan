#ifndef CH224_I2C_H
#define CH224_I2C_H

#include "stm32f1xx_hal.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct
{
  uint8_t address_7bit;
  uint8_t status_reg;
  uint8_t current_step_100ma;
  uint16_t max_current_ma;
  bool bc_active;
  bool qc2_active;
  bool qc3_active;
  bool pd_active;
  bool epr_active;
} ch224_i2c_snapshot_t;

bool ch224_i2c_init(I2C_HandleTypeDef *hi2c);
bool ch224_i2c_request_fixed_voltage(uint8_t request_code);
bool ch224_i2c_read_snapshot(ch224_i2c_snapshot_t *snapshot);
uint32_t ch224_i2c_get_last_error(void);
uint8_t ch224_i2c_get_address_7bit(void);

#endif /* CH224_I2C_H */
