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

#endif /* APP_TYPES_H */
