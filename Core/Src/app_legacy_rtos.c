#include "app_legacy_rtos.h"

#include "FreeRTOS.h"
#include "aircraft_presence.h"
#include "can_if.h"
#include "ch224_i2c.h"
#include "dronecan_node.h"
#include "log_uart.h"
#include "main.h"
#include "task.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#if APP_ENABLE_LEGACY_STACK

#define DRONECAN_NODE_ID            0x01U
#define KEY_DEBOUNCE_MS             50U
#define APP_NOTIFY_CAN_RX           (1UL << 0)
#define APP_NOTIFY_TRIGGER          (1UL << 1)
#define APP_TASK_WAIT_TIMEOUT_MS    1U
#define APP_STATS_PERIOD_MS         1000U
#define APP_SELF_TEST_TX_PERIOD_MS  1000U
#define APP_SELF_TEST_FRAME_ID      0x321U
#define APP_SELF_TEST_REASON_BOOT   0x42U
#define APP_SELF_TEST_REASON_PERIODIC 0x50U
#define APP_SELF_TEST_REASON_TRIGGER 0x54U
#define APP_AIRCRAFT_PRESENCE_ERROR_LOG_PERIOD_MS 1000U
#define APP_AIRCRAFT_PRESENCE_STATUS_LOG_PERIOD_MS 1000U

typedef struct
{
  char utc_raw[16];
  char utc_text[16];
  char lat_text[20];
  char lon_text[20];
  char hdop_text[16];
  char alt_text[16];
  char speed_text[16];
  char course_text[16];
  uint8_t fix_quality;
  uint8_t sats;
  uint8_t fix_type;
  bool valid;
} app_gps_summary_t;

typedef enum
{
  APP_AIRCRAFT_ERROR_NONE = 0,
  APP_AIRCRAFT_ERROR_UNCERTAIN,
  APP_AIRCRAFT_ERROR_ADC,
} app_aircraft_error_kind_t;

extern CAN_HandleTypeDef hcan;
extern I2C_HandleTypeDef hi2c1;
extern UART_HandleTypeDef huart3;

static TaskHandle_t s_legacy_task_handle = NULL;
static TickType_t s_trigger_key_last_tick = 0U;
static uint32_t s_legacy_last_tick = 0U;
static uint32_t s_rx_stat_last_frames = 0U;
static uint32_t s_rx_stat_last_overflow = 0U;
static uint32_t s_rx_stat_last_overflow_event = 0U;
static uint32_t s_rx_stat_last_tick = 0U;
static uint32_t s_uart_heartbeat_last_tick = 0U;
static uint32_t s_self_test_last_tx_tick = 0U;
static uint32_t s_self_test_tx_frames = 0U;
static uint32_t s_self_test_tx_failed = 0U;
static uint32_t s_self_test_stat_last_tx_frames = 0U;
static uint32_t s_self_test_stat_last_tx_failed = 0U;
static uint8_t s_self_test_sequence = 0U;
static uint32_t s_ch224_last_tick = 0U;
static bool s_ch224_online = false;
static bool s_ch224_request_sent = false;
static uint8_t s_gps_rx_byte = 0U;
static volatile uint8_t s_gps_rx_queue[APP_GPS_UART_RX_QUEUE_SIZE];
static volatile uint16_t s_gps_rx_head = 0U;
static volatile uint16_t s_gps_rx_tail = 0U;
static char s_gps_line_buffer[APP_GPS_UART_LINE_MAX];
static uint16_t s_gps_line_length = 0U;
static bool s_gps_line_overflow = false;
static volatile bool s_gps_queue_overflow_pending = false;
static volatile bool s_gps_restart_pending = false;
static volatile bool s_gps_error_pending = false;
static volatile uint32_t s_gps_error_code = HAL_UART_ERROR_NONE;
static app_gps_summary_t s_gps_summary = {0};
static char s_gps_last_emit_utc[16] = {0};
static aircraft_presence_state_t s_aircraft_presence_last_reported_state = AIRCRAFT_PRESENCE_UNKNOWN;
static uint32_t s_aircraft_presence_last_error_log_tick = 0U;
static uint32_t s_aircraft_presence_last_status_log_tick = 0U;
static app_aircraft_error_kind_t s_aircraft_presence_last_error_kind = APP_AIRCRAFT_ERROR_NONE;
static bool s_aircraft_presence_error_tick_valid = false;
static bool s_aircraft_presence_status_tick_valid = false;

static void app_legacy_init(void);
static void app_legacy_handle_trigger(void);
static void app_legacy_log_overflow_events(void);
static void app_legacy_log_stats(void);
static void app_legacy_log_uart_heartbeat(void);
static void app_legacy_service_gps(void);
static void app_legacy_flush_gps_events(void);
static void app_legacy_log_gps_summary(void);
static bool app_legacy_parse_gps_sentence(char *sentence);
static void app_legacy_restart_gps_receive(void);
static void app_legacy_run_periodic(void);
static bool app_legacy_is_loopback_self_test_mode(void);
static const char *app_legacy_runtime_mode_name(void);
static void app_legacy_service_runtime(void);
static bool app_legacy_send_self_test_frame(uint8_t reason_tag);
static void app_legacy_run_self_test_tx(void);
static void app_legacy_process_self_test_rx(void);
static void app_legacy_log_self_test_frame(const can_frame_t *frame);
static void app_legacy_service_ch224(void);
static void app_legacy_service_aircraft_presence(void);
static bool app_legacy_should_log_aircraft_error(uint32_t now_tick,
                                                 app_aircraft_error_kind_t error_kind);
static bool app_legacy_should_log_aircraft_status(uint32_t now_tick);
static void app_legacy_log_aircraft_presence_state(aircraft_presence_state_t state,
                                                   const aircraft_presence_sample_t *sample);
static void app_legacy_log_aircraft_presence_uncertain(const aircraft_presence_sample_t *sample);
static void app_legacy_log_aircraft_presence_adc_error(const aircraft_presence_sample_t *sample,
                                                       bool sample_valid);
static void app_legacy_notify_from_isr(uint32_t notify_flags,
                                       BaseType_t *px_higher_priority_task_woken);
static void app_legacy_copy_text(char *destination, size_t destination_size, const char *source);
static bool app_legacy_suffix_equals(const char *text, const char *suffix);
static bool app_legacy_format_gps_time(const char *utc_raw, char *destination, size_t destination_size);
static bool app_legacy_format_gps_coordinate(const char *value,
                                             char hemisphere,
                                             uint8_t degree_digits,
                                             char *destination,
                                             size_t destination_size);
static void app_legacy_prepare_gps_cycle(const char *utc_raw);
static const char *app_legacy_gps_fix_type_name(uint8_t fix_type);

void app_legacy_rtos_set_task_handle(osThreadId_t task_handle)
{
  s_legacy_task_handle = (TaskHandle_t)task_handle;
}

void app_legacy_rtos_task(void *argument)
{
  uint32_t notify_value = 0U;

  (void)argument;

  app_legacy_init();

  for (;;)
  {
    (void)xTaskNotifyWait(0U,
                          UINT32_MAX,
                          &notify_value,
                          pdMS_TO_TICKS(APP_TASK_WAIT_TIMEOUT_MS));

    if ((notify_value & APP_NOTIFY_TRIGGER) != 0U)
    {
      app_legacy_handle_trigger();
    }

    app_legacy_log_overflow_events();
    app_legacy_log_uart_heartbeat();
    app_legacy_service_runtime();
    app_legacy_log_stats();
  }
}

static void app_legacy_init(void)
{
  can_if_status_t can_status;
  uint32_t can_hal_err;
  char line[96];

  s_trigger_key_last_tick = 0U;
  s_legacy_last_tick = HAL_GetTick();
  s_uart_heartbeat_last_tick = s_legacy_last_tick;

  log_uart("CAN init begin\r\n");
  can_status = can_init_500k_ext(&hcan);
  if (can_status != CAN_IF_OK)
  {
    can_hal_err = can_if_get_last_hal_error();
    snprintf(line,
             sizeof(line),
             "CAN init failed, stage=%d err=0x%08lX\r\n",
             (int)can_status,
             (unsigned long)can_hal_err);
    log_uart(line);
    Error_Handler();
  }
  log_uart("CAN init ok\r\n");

  s_rx_stat_last_tick = HAL_GetTick();
  s_rx_stat_last_frames = can_if_get_rx_frame_count();
  s_rx_stat_last_overflow = can_if_get_rx_overflow_count();
  s_rx_stat_last_overflow_event = s_rx_stat_last_overflow;
  s_self_test_last_tx_tick = s_rx_stat_last_tick;
  s_self_test_tx_frames = 0U;
  s_self_test_tx_failed = 0U;
  s_self_test_stat_last_tx_frames = 0U;
  s_self_test_stat_last_tx_failed = 0U;
  s_self_test_sequence = 0U;
  s_ch224_last_tick = s_rx_stat_last_tick - APP_CH224_STATUS_PERIOD_MS;
  s_ch224_online = false;
  s_ch224_request_sent = false;
  s_gps_rx_head = 0U;
  s_gps_rx_tail = 0U;
  s_gps_line_length = 0U;
  s_gps_line_overflow = false;
  s_gps_queue_overflow_pending = false;
  s_gps_restart_pending = false;
  s_gps_error_pending = false;
  s_gps_error_code = HAL_UART_ERROR_NONE;
  (void)memset(&s_gps_summary, 0, sizeof(s_gps_summary));
  (void)memset(s_gps_last_emit_utc, 0, sizeof(s_gps_last_emit_utc));
  s_aircraft_presence_last_reported_state = AIRCRAFT_PRESENCE_UNKNOWN;
  s_aircraft_presence_last_error_log_tick = 0U;
  s_aircraft_presence_last_status_log_tick = 0U;
  s_aircraft_presence_last_error_kind = APP_AIRCRAFT_ERROR_NONE;
  s_aircraft_presence_error_tick_valid = false;
  s_aircraft_presence_status_tick_valid = false;
  aircraft_presence_reset();

#if APP_GPS_UART_LOG_ENABLE
  if (HAL_UART_Receive_IT(&huart3, &s_gps_rx_byte, 1U) == HAL_OK)
  {
    snprintf(line,
             sizeof(line),
             "GPS UART monitor enabled baud=%lu rx=USART3 tx=USART1\r\n",
             (unsigned long)huart3.Init.BaudRate);
  }
  else
  {
    s_gps_restart_pending = true;
    snprintf(line,
             sizeof(line),
             "GPS UART monitor start failed err=0x%08lX\r\n",
             (unsigned long)huart3.ErrorCode);
  }
  log_uart(line);
#endif

  if (app_legacy_is_loopback_self_test_mode())
  {
    log_uart("Loopback self-test mode\r\n");
    log_uart("Trigger_KEY sends an immediate self-test frame\r\n");

    if (app_legacy_send_self_test_frame(APP_SELF_TEST_REASON_BOOT))
    {
      log_uart("CAN self-test boot frame sent\r\n");
    }
    else
    {
      log_uart("CAN self-test boot frame send failed\r\n");
    }

    s_self_test_stat_last_tx_frames = s_self_test_tx_frames;
    s_self_test_stat_last_tx_failed = s_self_test_tx_failed;
  }
  else
  {
    dronecan_node_init(DRONECAN_NODE_ID);
    log_uart("DroneCAN node ready\r\n");
  }

  app_legacy_service_ch224();
}

static void app_legacy_handle_trigger(void)
{
  bool enqueued;
  uint16_t sent;

  log_uart("Trigger_KEY pressed\r\n");

  if (app_legacy_is_loopback_self_test_mode())
  {
    if (app_legacy_send_self_test_frame(APP_SELF_TEST_REASON_TRIGGER))
    {
      log_uart("CAN self-test trigger frame sent\r\n");
    }
    else
    {
      log_uart("CAN self-test trigger frame send failed\r\n");
    }
    return;
  }

  enqueued = dronecan_publish_emergency_launch();
  sent = dronecan_flush_tx();
  if (enqueued && (sent > 0U))
  {
    log_uart("EmergencyLaunch sent\r\n");
  }
  else if (!enqueued)
  {
    log_uart("EmergencyLaunch enqueue failed\r\n");
  }
  else
  {
    log_uart("EmergencyLaunch not sent (TX busy)\r\n");
  }
}

static void app_legacy_log_overflow_events(void)
{
  uint32_t overflow = can_if_get_rx_overflow_count();

  if (overflow != s_rx_stat_last_overflow_event)
  {
    char line[80];

    snprintf(line,
             sizeof(line),
             "CAN RX overflow: +%lu total=%lu\r\n",
             (unsigned long)(overflow - s_rx_stat_last_overflow_event),
             (unsigned long)overflow);
    log_uart(line);
    s_rx_stat_last_overflow_event = overflow;
  }
}

static void app_legacy_log_stats(void)
{
  uint32_t now_tick = HAL_GetTick();

  if ((now_tick - s_rx_stat_last_tick) >= APP_STATS_PERIOD_MS)
  {
    uint32_t frames = can_if_get_rx_frame_count();
    uint32_t overflow = can_if_get_rx_overflow_count();
    uint32_t error = can_if_get_live_hal_error();
    char line[128];

    if (app_legacy_is_loopback_self_test_mode())
    {
      snprintf(line,
               sizeof(line),
               "CAN self-test stat: tx=%lu/s fail=%lu/s rx=%lu/s ovf=%lu/s err=0x%08lX\r\n",
               (unsigned long)(s_self_test_tx_frames - s_self_test_stat_last_tx_frames),
               (unsigned long)(s_self_test_tx_failed - s_self_test_stat_last_tx_failed),
               (unsigned long)(frames - s_rx_stat_last_frames),
               (unsigned long)(overflow - s_rx_stat_last_overflow),
               (unsigned long)error);
      s_self_test_stat_last_tx_frames = s_self_test_tx_frames;
      s_self_test_stat_last_tx_failed = s_self_test_tx_failed;
    }
    else
    {
      uint32_t not_wanted = dronecan_get_rx_not_wanted_count();
      uint32_t rx_error = dronecan_get_rx_error_count();
      int16_t last_error = dronecan_get_last_rx_error();

      snprintf(line,
               sizeof(line),
               "CAN stat: rx=%lu/s ovf=%lu/s err=0x%08lX nw=%lu rxerr=%lu last=%d\r\n",
               (unsigned long)(frames - s_rx_stat_last_frames),
               (unsigned long)(overflow - s_rx_stat_last_overflow),
               (unsigned long)error,
               (unsigned long)not_wanted,
               (unsigned long)rx_error,
               (int)last_error);
    }

    log_uart(line);

    s_rx_stat_last_frames = frames;
    s_rx_stat_last_overflow = overflow;
    s_rx_stat_last_tick = now_tick;
  }
}

static void app_legacy_log_uart_heartbeat(void)
{
#if APP_UART_HEARTBEAT_ENABLE
  uint32_t now_tick = HAL_GetTick();

  if ((now_tick - s_uart_heartbeat_last_tick) >= APP_UART_HEARTBEAT_PERIOD_MS)
  {
    char line[64];

    snprintf(line,
             sizeof(line),
             "UART HB mode=%s tick=%lu\r\n",
             app_legacy_runtime_mode_name(),
             (unsigned long)now_tick);
    log_uart(line);
    s_uart_heartbeat_last_tick = now_tick;
  }
#endif
}

static void app_legacy_service_gps(void)
{
#if APP_GPS_UART_LOG_ENABLE
  while (s_gps_rx_head != s_gps_rx_tail)
  {
    uint8_t rx_byte = 0U;

    __disable_irq();
    if (s_gps_rx_head != s_gps_rx_tail)
    {
      rx_byte = s_gps_rx_queue[s_gps_rx_tail];
      s_gps_rx_tail = (uint16_t)((s_gps_rx_tail + 1U) % APP_GPS_UART_RX_QUEUE_SIZE);
    }
    else
    {
      __enable_irq();
      break;
    }
    __enable_irq();

    if (rx_byte == '\n')
    {
      if (s_gps_line_overflow)
      {
        log_uart("GPS SUM: <line overflow>\r\n");
      }
      else if (s_gps_line_length > 0U)
      {
        s_gps_line_buffer[s_gps_line_length] = '\0';
        (void)app_legacy_parse_gps_sentence(s_gps_line_buffer);
      }

      s_gps_line_length = 0U;
      s_gps_line_overflow = false;
      continue;
    }

    if (rx_byte == '\r')
    {
      continue;
    }

    if (s_gps_line_overflow)
    {
      continue;
    }

    if (s_gps_line_length < (APP_GPS_UART_LINE_MAX - 1U))
    {
      s_gps_line_buffer[s_gps_line_length] = (char)rx_byte;
      s_gps_line_length++;
    }
    else
    {
      s_gps_line_overflow = true;
    }
  }

  app_legacy_flush_gps_events();

  if (s_gps_restart_pending && (huart3.RxState == HAL_UART_STATE_READY))
  {
    app_legacy_restart_gps_receive();
  }
#endif
}

static void app_legacy_flush_gps_events(void)
{
#if APP_GPS_UART_LOG_ENABLE
  if (s_gps_queue_overflow_pending)
  {
    log_uart("GPS UART raw queue overflow\r\n");
    s_gps_queue_overflow_pending = false;
  }

  if (s_gps_error_pending)
  {
    char line[64];

    snprintf(line,
             sizeof(line),
             "GPS UART error: 0x%08lX\r\n",
             (unsigned long)s_gps_error_code);
    log_uart(line);
    s_gps_error_pending = false;
  }
#endif
}

static void app_legacy_log_gps_summary(void)
{
#if APP_GPS_UART_LOG_ENABLE
  char line[256];
  char alt_field[20];
  char speed_field[20];
  char course_field[20];
  const char *fix_text;
  const char *valid_text;
  const char *lat_text;
  const char *lon_text;
  const char *hdop_text;

  if (s_gps_summary.utc_raw[0] == '\0')
  {
    return;
  }

  if (strncmp(s_gps_last_emit_utc, s_gps_summary.utc_raw, sizeof(s_gps_last_emit_utc)) == 0)
  {
    return;
  }

  fix_text = app_legacy_gps_fix_type_name(s_gps_summary.fix_type);
  valid_text = s_gps_summary.valid ? "Y" : "N";
  lat_text = (s_gps_summary.lat_text[0] != '\0') ? s_gps_summary.lat_text : "--";
  lon_text = (s_gps_summary.lon_text[0] != '\0') ? s_gps_summary.lon_text : "--";
  hdop_text = (s_gps_summary.hdop_text[0] != '\0') ? s_gps_summary.hdop_text : "--";
  if (s_gps_summary.alt_text[0] != '\0')
  {
    (void)snprintf(alt_field, sizeof(alt_field), "%sm", s_gps_summary.alt_text);
  }
  else
  {
    app_legacy_copy_text(alt_field, sizeof(alt_field), "--");
  }

  if (s_gps_summary.speed_text[0] != '\0')
  {
    (void)snprintf(speed_field, sizeof(speed_field), "%skm/h", s_gps_summary.speed_text);
  }
  else
  {
    app_legacy_copy_text(speed_field, sizeof(speed_field), "--");
  }

  if (s_gps_summary.course_text[0] != '\0')
  {
    (void)snprintf(course_field, sizeof(course_field), "%sdeg", s_gps_summary.course_text);
  }
  else
  {
    app_legacy_copy_text(course_field, sizeof(course_field), "--");
  }

  (void)snprintf(line,
                 sizeof(line),
                 "GPS SUM: utc=%s fix=%s q=%u valid=%s sats=%02u hdop=%s lat=%s lon=%s alt=%s spd=%s cog=%s\r\n",
                 (s_gps_summary.utc_text[0] != '\0') ? s_gps_summary.utc_text : s_gps_summary.utc_raw,
                 fix_text,
                 (unsigned int)s_gps_summary.fix_quality,
                 valid_text,
                 (unsigned int)s_gps_summary.sats,
                 hdop_text,
                 lat_text,
                 lon_text,
                 alt_field,
                 speed_field,
                 course_field);
  log_uart(line);
#else
  return;
#endif

  app_legacy_copy_text(s_gps_last_emit_utc, sizeof(s_gps_last_emit_utc), s_gps_summary.utc_raw);
}

static bool app_legacy_parse_gps_sentence(char *sentence)
{
#if APP_GPS_UART_LOG_ENABLE
  char *fields[20] = {0};
  char *cursor;
  char *checksum;
  size_t field_count = 0U;

  if ((sentence == NULL) || (sentence[0] == '\0'))
  {
    return false;
  }

  checksum = strchr(sentence, '*');
  if (checksum != NULL)
  {
    *checksum = '\0';
  }

  cursor = sentence;
  while ((field_count < (sizeof(fields) / sizeof(fields[0]))) && (cursor != NULL))
  {
    fields[field_count++] = cursor;
    cursor = strchr(cursor, ',');
    if (cursor != NULL)
    {
      *cursor = '\0';
      cursor++;
    }
  }

  if ((field_count == 0U) || (fields[0] == NULL))
  {
    return false;
  }

  if (app_legacy_suffix_equals(fields[0], "RMC"))
  {
    if (field_count > 1U)
    {
      app_legacy_prepare_gps_cycle(fields[1]);
      (void)app_legacy_format_gps_time(fields[1], s_gps_summary.utc_text, sizeof(s_gps_summary.utc_text));
    }

    if (field_count > 2U)
    {
      s_gps_summary.valid = (fields[2][0] == 'A');
    }

    if ((field_count > 4U) && (field_count > 6U))
    {
      (void)app_legacy_format_gps_coordinate(fields[3],
                                             (field_count > 4U) ? fields[4][0] : '\0',
                                             2U,
                                             s_gps_summary.lat_text,
                                             sizeof(s_gps_summary.lat_text));
      (void)app_legacy_format_gps_coordinate(fields[5],
                                             (field_count > 6U) ? fields[6][0] : '\0',
                                             3U,
                                             s_gps_summary.lon_text,
                                             sizeof(s_gps_summary.lon_text));
    }

    if (field_count > 7U)
    {
      app_legacy_copy_text(s_gps_summary.speed_text, sizeof(s_gps_summary.speed_text), fields[7]);
    }

    if (field_count > 8U)
    {
      app_legacy_copy_text(s_gps_summary.course_text, sizeof(s_gps_summary.course_text), fields[8]);
    }

    return false;
  }

  if (app_legacy_suffix_equals(fields[0], "VTG"))
  {
    if (field_count > 1U)
    {
      app_legacy_copy_text(s_gps_summary.course_text, sizeof(s_gps_summary.course_text), fields[1]);
    }

    if (field_count > 7U)
    {
      app_legacy_copy_text(s_gps_summary.speed_text, sizeof(s_gps_summary.speed_text), fields[7]);
    }

    return false;
  }

  if (app_legacy_suffix_equals(fields[0], "GGA"))
  {
    if (field_count > 1U)
    {
      app_legacy_prepare_gps_cycle(fields[1]);
      (void)app_legacy_format_gps_time(fields[1], s_gps_summary.utc_text, sizeof(s_gps_summary.utc_text));
    }

    if (field_count > 5U)
    {
      (void)app_legacy_format_gps_coordinate(fields[2],
                                             fields[3][0],
                                             2U,
                                             s_gps_summary.lat_text,
                                             sizeof(s_gps_summary.lat_text));
      (void)app_legacy_format_gps_coordinate(fields[4],
                                             fields[5][0],
                                             3U,
                                             s_gps_summary.lon_text,
                                             sizeof(s_gps_summary.lon_text));
    }

    if (field_count > 6U)
    {
      s_gps_summary.fix_quality = (uint8_t)((fields[6][0] >= '0') && (fields[6][0] <= '9') ? (fields[6][0] - '0') : 0U);
    }

    if (field_count > 7U)
    {
      s_gps_summary.sats = 0U;
      for (size_t index = 0U; fields[7][index] != '\0'; index++)
      {
        if ((fields[7][index] < '0') || (fields[7][index] > '9'))
        {
          break;
        }

        s_gps_summary.sats = (uint8_t)((s_gps_summary.sats * 10U) + (uint8_t)(fields[7][index] - '0'));
      }
    }

    if (field_count > 8U)
    {
      app_legacy_copy_text(s_gps_summary.hdop_text, sizeof(s_gps_summary.hdop_text), fields[8]);
    }

    if (field_count > 9U)
    {
      app_legacy_copy_text(s_gps_summary.alt_text, sizeof(s_gps_summary.alt_text), fields[9]);
    }

    return false;
  }

  if (app_legacy_suffix_equals(fields[0], "GSA"))
  {
    if ((field_count > 2U) && (fields[2][0] >= '0') && (fields[2][0] <= '9'))
    {
      s_gps_summary.fix_type = (uint8_t)(fields[2][0] - '0');
    }

    if ((field_count > 16U) && (s_gps_summary.hdop_text[0] == '\0'))
    {
      app_legacy_copy_text(s_gps_summary.hdop_text, sizeof(s_gps_summary.hdop_text), fields[16]);
    }

    return false;
  }

  if (app_legacy_suffix_equals(fields[0], "GLL"))
  {
    if (field_count > 5U)
    {
      app_legacy_prepare_gps_cycle(fields[5]);
      (void)app_legacy_format_gps_time(fields[5], s_gps_summary.utc_text, sizeof(s_gps_summary.utc_text));
    }

    if (field_count > 4U)
    {
      (void)app_legacy_format_gps_coordinate(fields[1],
                                             fields[2][0],
                                             2U,
                                             s_gps_summary.lat_text,
                                             sizeof(s_gps_summary.lat_text));
      (void)app_legacy_format_gps_coordinate(fields[3],
                                             fields[4][0],
                                             3U,
                                             s_gps_summary.lon_text,
                                             sizeof(s_gps_summary.lon_text));
    }

    if (field_count > 6U)
    {
      s_gps_summary.valid = (fields[6][0] == 'A');
    }

    app_legacy_log_gps_summary();
    return true;
  }
#else
  (void)sentence;
#endif

  return false;
}

static void app_legacy_copy_text(char *destination, size_t destination_size, const char *source)
{
  size_t index = 0U;

  if ((destination == NULL) || (destination_size == 0U))
  {
    return;
  }

  destination[0] = '\0';
  if (source == NULL)
  {
    return;
  }

  while ((source[index] != '\0') && ((index + 1U) < destination_size))
  {
    destination[index] = source[index];
    index++;
  }

  destination[index] = '\0';
}

static bool app_legacy_suffix_equals(const char *text, const char *suffix)
{
  size_t text_length;
  size_t suffix_length;

  if ((text == NULL) || (suffix == NULL))
  {
    return false;
  }

  text_length = strlen(text);
  suffix_length = strlen(suffix);
  if (text_length < suffix_length)
  {
    return false;
  }

  return (strncmp(&text[text_length - suffix_length], suffix, suffix_length) == 0);
}

static bool app_legacy_format_gps_time(const char *utc_raw, char *destination, size_t destination_size)
{
  if ((destination == NULL) || (destination_size == 0U))
  {
    return false;
  }

  destination[0] = '\0';
  if ((utc_raw == NULL) || (strlen(utc_raw) < 6U))
  {
    return false;
  }

  for (size_t index = 0U; index < 6U; index++)
  {
    if ((utc_raw[index] < '0') || (utc_raw[index] > '9'))
    {
      return false;
    }
  }

  (void)snprintf(destination,
                 destination_size,
                 "%c%c:%c%c:%c%c",
                 utc_raw[0],
                 utc_raw[1],
                 utc_raw[2],
                 utc_raw[3],
                 utc_raw[4],
                 utc_raw[5]);
  return true;
}

static bool app_legacy_format_gps_coordinate(const char *value,
                                             char hemisphere,
                                             uint8_t degree_digits,
                                             char *destination,
                                             size_t destination_size)
{
  const char *decimal_point;
  size_t integer_length;
  uint32_t degrees = 0U;
  uint32_t minute_scaled = 0U;
  uint32_t minute_scale = 1U;
  uint64_t decimal_degrees_scaled;
  uint32_t decimal_whole;
  uint32_t decimal_fraction;
  const uint32_t decimal_scale = 1000000UL;
  size_t index;

  if ((destination == NULL) || (destination_size == 0U))
  {
    return false;
  }

  destination[0] = '\0';
  if ((value == NULL) || (value[0] == '\0'))
  {
    return false;
  }

  decimal_point = strchr(value, '.');
  integer_length = (decimal_point != NULL) ? (size_t)(decimal_point - value) : strlen(value);
  if (integer_length <= degree_digits)
  {
    return false;
  }

  for (index = 0U; index < degree_digits; index++)
  {
    if ((value[index] < '0') || (value[index] > '9'))
    {
      return false;
    }
    degrees = (degrees * 10U) + (uint32_t)(value[index] - '0');
  }

  for (index = degree_digits; index < integer_length; index++)
  {
    if ((value[index] < '0') || (value[index] > '9'))
    {
      return false;
    }
    minute_scaled = (minute_scaled * 10U) + (uint32_t)(value[index] - '0');
  }

  if (minute_scaled >= 60U)
  {
    return false;
  }

  if (decimal_point != NULL)
  {
    for (index = 1U; decimal_point[index] != '\0'; index++)
    {
      if ((decimal_point[index] < '0') || (decimal_point[index] > '9'))
      {
        return false;
      }

      if (minute_scale < 1000000UL)
      {
        minute_scaled = (minute_scaled * 10U) + (uint32_t)(decimal_point[index] - '0');
        minute_scale *= 10U;
      }
    }
  }

  if (minute_scaled >= (60U * minute_scale))
  {
    return false;
  }

  decimal_degrees_scaled = ((uint64_t)degrees * (uint64_t)decimal_scale) +
                           ((((uint64_t)minute_scaled * (uint64_t)decimal_scale) +
                             ((uint64_t)30U * (uint64_t)minute_scale)) /
                            ((uint64_t)60U * (uint64_t)minute_scale));
  decimal_whole = (uint32_t)(decimal_degrees_scaled / (uint64_t)decimal_scale);
  decimal_fraction = (uint32_t)(decimal_degrees_scaled % (uint64_t)decimal_scale);

  if ((hemisphere == 'S') || (hemisphere == 'W'))
  {
    (void)snprintf(destination,
                   destination_size,
                   "-%lu.%06lu",
                   (unsigned long)decimal_whole,
                   (unsigned long)decimal_fraction);
  }
  else
  {
    (void)snprintf(destination,
                   destination_size,
                   "%lu.%06lu",
                   (unsigned long)decimal_whole,
                   (unsigned long)decimal_fraction);
  }

  return true;
}

static void app_legacy_prepare_gps_cycle(const char *utc_raw)
{
  if ((utc_raw == NULL) || (utc_raw[0] == '\0'))
  {
    return;
  }

  if (strncmp(s_gps_summary.utc_raw, utc_raw, sizeof(s_gps_summary.utc_raw)) == 0)
  {
    return;
  }

  (void)memset(&s_gps_summary, 0, sizeof(s_gps_summary));
  app_legacy_copy_text(s_gps_summary.utc_raw, sizeof(s_gps_summary.utc_raw), utc_raw);
}

static const char *app_legacy_gps_fix_type_name(uint8_t fix_type)
{
  switch (fix_type)
  {
    case 1U:
      return "NONE";
    case 2U:
      return "2D";
    case 3U:
      return "3D";
    default:
      return "--";
  }
}

static void app_legacy_restart_gps_receive(void)
{
#if APP_GPS_UART_LOG_ENABLE
  if (HAL_UART_Receive_IT(&huart3, &s_gps_rx_byte, 1U) == HAL_OK)
  {
    s_gps_restart_pending = false;
    return;
  }

  s_gps_error_code = huart3.ErrorCode;
  s_gps_error_pending = true;
#endif
}

static bool app_legacy_is_loopback_self_test_mode(void)
{
#if (APP_CAN_RUNTIME_MODE == APP_CAN_RUNTIME_MODE_LOOPBACK_SELF_TEST)
  return true;
#else
  return false;
#endif
}

static const char *app_legacy_runtime_mode_name(void)
{
  if (app_legacy_is_loopback_self_test_mode())
  {
    return "loopback";
  }

  return "dronecan";
}

static void app_legacy_service_runtime(void)
{
  app_legacy_service_gps();
  app_legacy_service_ch224();
  app_legacy_service_aircraft_presence();

  if (app_legacy_is_loopback_self_test_mode())
  {
    app_legacy_run_self_test_tx();
    app_legacy_process_self_test_rx();
    return;
  }

  dronecan_process_rx();
  dronecan_flush_tx();
  app_legacy_run_periodic();
}

static void app_legacy_service_aircraft_presence(void)
{
  aircraft_presence_sample_t sample = {0};
  uint32_t now_tick = HAL_GetTick();
  aircraft_presence_state_t current_state;
  bool sample_valid;
  bool last_sample_valid;

  sample_valid = aircraft_presence_sample(&sample);
  if (!sample_valid)
  {
    last_sample_valid = aircraft_presence_get_last_sample(&sample);
    if (app_legacy_should_log_aircraft_error(now_tick, APP_AIRCRAFT_ERROR_ADC))
    {
      app_legacy_log_aircraft_presence_adc_error(&sample, last_sample_valid);
    }
    return;
  }

  if (aircraft_presence_is_uncertain_sample(&sample))
  {
    if (app_legacy_should_log_aircraft_error(now_tick, APP_AIRCRAFT_ERROR_UNCERTAIN))
    {
      app_legacy_log_aircraft_presence_uncertain(&sample);
    }
    (void)aircraft_presence_update(&sample);
    return;
  }

  s_aircraft_presence_last_error_kind = APP_AIRCRAFT_ERROR_NONE;
  s_aircraft_presence_error_tick_valid = false;

  current_state = aircraft_presence_update(&sample);
  if (current_state != s_aircraft_presence_last_reported_state)
  {
    s_aircraft_presence_last_reported_state = current_state;
    s_aircraft_presence_last_status_log_tick = now_tick;
    s_aircraft_presence_status_tick_valid = true;
    app_legacy_log_aircraft_presence_state(s_aircraft_presence_last_reported_state, &sample);
    return;
  }

  if (app_legacy_should_log_aircraft_status(now_tick))
  {
    app_legacy_log_aircraft_presence_state(current_state, &sample);
  }
}

static bool app_legacy_should_log_aircraft_error(uint32_t now_tick,
                                                 app_aircraft_error_kind_t error_kind)
{
  if ((s_aircraft_presence_last_error_kind != error_kind) ||
      !s_aircraft_presence_error_tick_valid)
  {
    s_aircraft_presence_last_error_kind = error_kind;
    s_aircraft_presence_last_error_log_tick = now_tick;
    s_aircraft_presence_error_tick_valid = true;
    return true;
  }

  if ((now_tick - s_aircraft_presence_last_error_log_tick) >=
      APP_AIRCRAFT_PRESENCE_ERROR_LOG_PERIOD_MS)
  {
    s_aircraft_presence_last_error_log_tick = now_tick;
    return true;
  }

  return false;
}

static bool app_legacy_should_log_aircraft_status(uint32_t now_tick)
{
  if (!s_aircraft_presence_status_tick_valid)
  {
    s_aircraft_presence_last_status_log_tick = now_tick;
    s_aircraft_presence_status_tick_valid = true;
    return true;
  }

  if ((now_tick - s_aircraft_presence_last_status_log_tick) >=
      APP_AIRCRAFT_PRESENCE_STATUS_LOG_PERIOD_MS)
  {
    s_aircraft_presence_last_status_log_tick = now_tick;
    return true;
  }

  return false;
}

static void app_legacy_log_aircraft_presence_state(aircraft_presence_state_t state,
                                                   const aircraft_presence_sample_t *sample)
{
  char line[96];
  const char *state_text = (state == AIRCRAFT_PRESENCE_PRESENT) ? "present" : "absent";

  snprintf(line,
           sizeof(line),
           "AIRCRAFT presence=%s det1=%umV det2=%umV\r\n",
           state_text,
           (unsigned int)sample->det1_mv,
           (unsigned int)sample->det2_mv);
  log_uart(line);
}

static void app_legacy_log_aircraft_presence_uncertain(const aircraft_presence_sample_t *sample)
{
  char line[96];

  snprintf(line,
           sizeof(line),
           "AIRCRAFT presence=uncertain det1=%umV det2=%umV\r\n",
           (unsigned int)sample->det1_mv,
           (unsigned int)sample->det2_mv);
  log_uart(line);
}

static void app_legacy_log_aircraft_presence_adc_error(const aircraft_presence_sample_t *sample,
                                                       bool sample_valid)
{
  char line[96];

  if (!sample_valid)
  {
    log_uart("AIRCRAFT adc_error det1=NA det2=NA\r\n");
    return;
  }

  snprintf(line,
           sizeof(line),
           "AIRCRAFT adc_error det1=%umV det2=%umV\r\n",
           (unsigned int)sample->det1_mv,
           (unsigned int)sample->det2_mv);
  log_uart(line);
}

static void app_legacy_run_periodic(void)
{
  uint32_t now_tick = HAL_GetTick();

  while (s_legacy_last_tick != now_tick)
  {
    s_legacy_last_tick++;
    dronecan_periodic_1ms();
  }
}

static bool app_legacy_send_self_test_frame(uint8_t reason_tag)
{
  can_frame_t frame = {0};
  bool sent;

  frame.id = APP_SELF_TEST_FRAME_ID;
  frame.ide = 0U;
  frame.dlc = 8U;
  frame.data[0] = 0xA5U;
  frame.data[1] = reason_tag;
  frame.data[2] = s_self_test_sequence;
  frame.data[3] = (uint8_t)(0xFFU - s_self_test_sequence);
  frame.data[4] = 0x11U;
  frame.data[5] = 0x22U;
  frame.data[6] = 0x33U;
  frame.data[7] = 0x44U;

  sent = can_send_frame(&frame);
  if (sent)
  {
    s_self_test_tx_frames++;
    s_self_test_sequence++;
  }
  else
  {
    s_self_test_tx_failed++;
  }

  return sent;
}

static void app_legacy_run_self_test_tx(void)
{
  uint32_t now_tick = HAL_GetTick();

  if ((now_tick - s_self_test_last_tx_tick) >= APP_SELF_TEST_TX_PERIOD_MS)
  {
    s_self_test_last_tx_tick = now_tick;

    if (!app_legacy_send_self_test_frame(APP_SELF_TEST_REASON_PERIODIC))
    {
      log_uart("CAN self-test periodic frame send failed\r\n");
    }
  }
}

static void app_legacy_process_self_test_rx(void)
{
  can_frame_t frame = {0};

  while (can_pop_rx_frame(&frame))
  {
    app_legacy_log_self_test_frame(&frame);
  }
}

static void app_legacy_log_self_test_frame(const can_frame_t *frame)
{
  char line[128];
  int length;

  if (frame == NULL)
  {
    return;
  }

  length = snprintf(line,
                    sizeof(line),
                    "CAN self-test RX: id=0x%08lX ide=%u dlc=%u data=",
                    (unsigned long)frame->id,
                    (unsigned int)frame->ide,
                    (unsigned int)frame->dlc);
  if ((length < 0) || ((size_t)length >= sizeof(line)))
  {
    log_uart("CAN self-test RX: format error\r\n");
    return;
  }

  for (uint8_t i = 0U; i < frame->dlc; i++)
  {
    int written = snprintf(&line[length],
                           sizeof(line) - (size_t)length,
                           ((i + 1U) < frame->dlc) ? "%02X " : "%02X",
                           frame->data[i]);
    if (written < 0)
    {
      log_uart("CAN self-test RX: format error\r\n");
      return;
    }

    if ((size_t)written >= (sizeof(line) - (size_t)length))
    {
      line[sizeof(line) - 3U] = '\r';
      line[sizeof(line) - 2U] = '\n';
      line[sizeof(line) - 1U] = '\0';
      log_uart(line);
      return;
    }

    length += written;
  }

  if ((size_t)length <= (sizeof(line) - 3U))
  {
    line[length++] = '\r';
    line[length++] = '\n';
    line[length] = '\0';
  }

  log_uart(line);
}

static void app_legacy_service_ch224(void)
{
#if APP_CH224_ENABLE
  uint32_t now_tick = HAL_GetTick();
  ch224_i2c_snapshot_t snapshot = {0};
  char line[128];

  if ((now_tick - s_ch224_last_tick) < APP_CH224_STATUS_PERIOD_MS)
  {
    return;
  }
  s_ch224_last_tick = now_tick;

  if (!s_ch224_online)
  {
    if (!ch224_i2c_init(&hi2c1))
    {
      snprintf(line,
               sizeof(line),
               "CH224 probe failed err=0x%08lX\r\n",
               (unsigned long)ch224_i2c_get_last_error());
      log_uart(line);
      return;
    }

    s_ch224_online = true;
    snprintf(line,
             sizeof(line),
             "CH224 ready addr=0x%02X\r\n",
             (unsigned int)ch224_i2c_get_address_7bit());
    log_uart(line);
  }

  if (!s_ch224_request_sent)
  {
    if (!ch224_i2c_request_fixed_voltage(APP_CH224_REQUEST_VOLTAGE_20V))
    {
      snprintf(line,
               sizeof(line),
               "CH224 request 20V failed err=0x%08lX\r\n",
               (unsigned long)ch224_i2c_get_last_error());
      log_uart(line);
      return;
    }

    s_ch224_request_sent = true;
    log_uart("CH224 request 20V issued via I2C\r\n");
    return;
  }

  if (!ch224_i2c_read_snapshot(&snapshot))
  {
    snprintf(line,
             sizeof(line),
             "CH224 read failed err=0x%08lX\r\n",
             (unsigned long)ch224_i2c_get_last_error());
    log_uart(line);
    s_ch224_online = false;
    s_ch224_request_sent = false;
    return;
  }

  snprintf(line,
           sizeof(line),
           "CH224 stat: addr=0x%02X reg09=0x%02X pd=%u epr=%u curr=%umA req=20V\r\n",
           (unsigned int)snapshot.address_7bit,
           (unsigned int)snapshot.status_reg,
           snapshot.pd_active ? 1U : 0U,
           snapshot.epr_active ? 1U : 0U,
           (unsigned int)snapshot.max_current_ma);
  log_uart(line);
#endif
}

static void app_legacy_notify_from_isr(uint32_t notify_flags,
                                       BaseType_t *px_higher_priority_task_woken)
{
  if (s_legacy_task_handle != NULL)
  {
    (void)xTaskNotifyFromISR(s_legacy_task_handle,
                             notify_flags,
                             eSetBits,
                             px_higher_priority_task_woken);
  }
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  TickType_t current_tick;
  BaseType_t x_higher_priority_task_woken = pdFALSE;

  if (GPIO_Pin != Trigger_KEY_Pin)
  {
    return;
  }

  current_tick = xTaskGetTickCountFromISR();
  if ((current_tick - s_trigger_key_last_tick) < pdMS_TO_TICKS(KEY_DEBOUNCE_MS))
  {
    return;
  }

  s_trigger_key_last_tick = current_tick;
  app_legacy_notify_from_isr(APP_NOTIFY_TRIGGER, &x_higher_priority_task_woken);
  portYIELD_FROM_ISR(x_higher_priority_task_woken);
}

void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan_instance)
{
  BaseType_t x_higher_priority_task_woken = pdFALSE;

  can_on_rx_irq(hcan_instance);
  app_legacy_notify_from_isr(APP_NOTIFY_CAN_RX, &x_higher_priority_task_woken);
  portYIELD_FROM_ISR(x_higher_priority_task_woken);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
#if APP_GPS_UART_LOG_ENABLE
  uint16_t next_head;

  if (huart != &huart3)
  {
    return;
  }

  next_head = (uint16_t)((s_gps_rx_head + 1U) % APP_GPS_UART_RX_QUEUE_SIZE);
  if (next_head == s_gps_rx_tail)
  {
    s_gps_queue_overflow_pending = true;
  }
  else
  {
    s_gps_rx_queue[s_gps_rx_head] = s_gps_rx_byte;
    s_gps_rx_head = next_head;
  }

  if (HAL_UART_Receive_IT(&huart3, &s_gps_rx_byte, 1U) != HAL_OK)
  {
    s_gps_restart_pending = true;
  }
#else
  (void)huart;
#endif
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
#if APP_GPS_UART_LOG_ENABLE
  if (huart != &huart3)
  {
    return;
  }

  s_gps_error_code = huart->ErrorCode;
  s_gps_error_pending = true;
  s_gps_restart_pending = true;
#else
  (void)huart;
#endif
}

#else

void app_legacy_rtos_set_task_handle(osThreadId_t task_handle)
{
  (void)task_handle;
}

void app_legacy_rtos_task(void *argument)
{
  (void)argument;

  for (;;)
  {
    vTaskDelay(pdMS_TO_TICKS(1000U));
  }
}

#endif /* APP_ENABLE_LEGACY_STACK */
