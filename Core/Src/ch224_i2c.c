#include "ch224_i2c.h"

#define CH224_I2C_PROBE_TRIALS          2U
#define CH224_I2C_TIMEOUT_MS            100U
#define CH224_I2C_ADDR_PRIMARY_7BIT     0x22U
#define CH224_I2C_ADDR_SECONDARY_7BIT   0x23U
#define CH224_I2C_REG_STATUS            0x09U
#define CH224_I2C_REG_VOLTAGE_CONTROL   0x0AU
#define CH224_I2C_REG_CURRENT           0x50U
#define CH224_I2C_STATUS_BC_ACTIVE      (1U << 0)
#define CH224_I2C_STATUS_QC2_ACTIVE     (1U << 1)
#define CH224_I2C_STATUS_QC3_ACTIVE     (1U << 2)
#define CH224_I2C_STATUS_PD_ACTIVE      (1U << 3)
#define CH224_I2C_STATUS_EPR_ACTIVE     (1U << 4)
#define CH224_I2C_ERROR_PARAM           0xFFFFFFFFU

static I2C_HandleTypeDef *s_hi2c = NULL;
static uint8_t s_address_7bit = 0U;
static uint32_t s_last_error = 0U;

static bool ch224_i2c_probe_address(uint8_t address_7bit)
{
  if (HAL_I2C_IsDeviceReady(s_hi2c,
                            (uint16_t)(address_7bit << 1),
                            CH224_I2C_PROBE_TRIALS,
                            CH224_I2C_TIMEOUT_MS) != HAL_OK)
  {
    s_last_error = HAL_I2C_GetError(s_hi2c);
    return false;
  }

  s_address_7bit = address_7bit;
  s_last_error = HAL_I2C_ERROR_NONE;
  return true;
}

static bool ch224_i2c_read_u8(uint8_t reg, uint8_t *value)
{
  if ((s_hi2c == NULL) || (value == NULL) || (s_address_7bit == 0U))
  {
    return false;
  }

  if (HAL_I2C_Mem_Read(s_hi2c,
                       (uint16_t)(s_address_7bit << 1),
                       reg,
                       I2C_MEMADD_SIZE_8BIT,
                       value,
                       1U,
                       CH224_I2C_TIMEOUT_MS) != HAL_OK)
  {
    s_last_error = HAL_I2C_GetError(s_hi2c);
    return false;
  }

  s_last_error = HAL_I2C_ERROR_NONE;
  return true;
}

bool ch224_i2c_init(I2C_HandleTypeDef *hi2c)
{
  if (hi2c == NULL)
  {
    s_hi2c = NULL;
    s_address_7bit = 0U;
    s_last_error = CH224_I2C_ERROR_PARAM;
    return false;
  }

  s_hi2c = hi2c;
  s_address_7bit = 0U;
  s_last_error = HAL_I2C_ERROR_NONE;

  if (ch224_i2c_probe_address(CH224_I2C_ADDR_PRIMARY_7BIT))
  {
    return true;
  }

  return ch224_i2c_probe_address(CH224_I2C_ADDR_SECONDARY_7BIT);
}

bool ch224_i2c_request_fixed_voltage(uint8_t request_code)
{
  if ((s_hi2c == NULL) || (s_address_7bit == 0U))
  {
    return false;
  }

  if (HAL_I2C_Mem_Write(s_hi2c,
                        (uint16_t)(s_address_7bit << 1),
                        CH224_I2C_REG_VOLTAGE_CONTROL,
                        I2C_MEMADD_SIZE_8BIT,
                        &request_code,
                        1U,
                        CH224_I2C_TIMEOUT_MS) != HAL_OK)
  {
    s_last_error = HAL_I2C_GetError(s_hi2c);
    return false;
  }

  s_last_error = HAL_I2C_ERROR_NONE;
  return true;
}

bool ch224_i2c_read_snapshot(ch224_i2c_snapshot_t *snapshot)
{
  uint8_t status_reg = 0U;
  uint8_t current_reg = 0U;

  if (snapshot == NULL)
  {
    return false;
  }

  if (!ch224_i2c_read_u8(CH224_I2C_REG_STATUS, &status_reg))
  {
    return false;
  }

  if (!ch224_i2c_read_u8(CH224_I2C_REG_CURRENT, &current_reg))
  {
    return false;
  }

  snapshot->address_7bit = s_address_7bit;
  snapshot->status_reg = status_reg;
  snapshot->current_step_100ma = current_reg;
  snapshot->max_current_ma = (uint16_t)current_reg * 100U;
  snapshot->bc_active = (status_reg & CH224_I2C_STATUS_BC_ACTIVE) != 0U;
  snapshot->qc2_active = (status_reg & CH224_I2C_STATUS_QC2_ACTIVE) != 0U;
  snapshot->qc3_active = (status_reg & CH224_I2C_STATUS_QC3_ACTIVE) != 0U;
  snapshot->pd_active = (status_reg & CH224_I2C_STATUS_PD_ACTIVE) != 0U;
  snapshot->epr_active = (status_reg & CH224_I2C_STATUS_EPR_ACTIVE) != 0U;

  return true;
}

uint32_t ch224_i2c_get_last_error(void)
{
  return s_last_error;
}

uint8_t ch224_i2c_get_address_7bit(void)
{
  return s_address_7bit;
}
