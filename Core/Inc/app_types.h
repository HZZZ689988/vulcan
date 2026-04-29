#ifndef APP_TYPES_H
#define APP_TYPES_H

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
  APP_EVENT_NONE = 0,
  APP_EVENT_KEY_EDGE,
  APP_EVENT_RK_INT_EDGE,
  APP_EVENT_CAN_CONTROL_COMMAND,
  APP_EVENT_FAULT,
  APP_EVENT_PERIODIC_TICK
} app_event_kind_t;

typedef struct
{
  app_event_kind_t kind;
  uint32_t timestamp_ms;
  uint32_t arg0;
  uint32_t arg1;
} app_event_t;

typedef enum
{
  RK_CTRL_REQ_POWERKEY_PULSE = 0,
  RK_CTRL_REQ_RESET_PULSE,
  RK_CTRL_REQ_WAKE_PULSE
} rk_ctrl_request_t;

typedef struct
{
  float battery_voltage;
  float latitude;
  float longitude;
  float roll;
  float pitch;
  float yaw;
} telemetry_snapshot_t;

typedef struct
{
  uint16_t det1_raw;
  uint16_t det2_raw;
  uint16_t det1_mv;
  uint16_t det2_mv;
} aircraft_presence_sample_t;

typedef enum
{
  AIRCRAFT_PRESENCE_ADC_STAGE_IDLE = 0,
  AIRCRAFT_PRESENCE_ADC_STAGE_CONFIG,
  AIRCRAFT_PRESENCE_ADC_STAGE_START,
  AIRCRAFT_PRESENCE_ADC_STAGE_POLL,
  AIRCRAFT_PRESENCE_ADC_STAGE_READ,
  AIRCRAFT_PRESENCE_ADC_STAGE_STOP,
  AIRCRAFT_PRESENCE_ADC_STAGE_DONE,
  AIRCRAFT_PRESENCE_ADC_STAGE_ERROR,
} aircraft_presence_adc_stage_t;

typedef struct
{
  aircraft_presence_adc_stage_t stage;
  uint32_t channel;
  uint32_t hal_status;
  uint32_t hal_error;
  uint32_t adc_state;
  uint32_t tick_ms;
} aircraft_presence_adc_diag_t;

typedef enum
{
  AIRCRAFT_PRESENCE_UNKNOWN = 0,
  AIRCRAFT_PRESENCE_ABSENT,
  AIRCRAFT_PRESENCE_PRESENT,
} aircraft_presence_state_t;

#endif /* APP_TYPES_H */
