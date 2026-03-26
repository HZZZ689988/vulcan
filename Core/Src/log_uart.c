#include "log_uart.h"
#include "main.h"
#include <string.h>

#define LOG_UART_TIMEOUT_MS 100U

void log_uart(const char *text)
{
  if (text == NULL)
  {
    return;
  }

  HAL_UART_Transmit(&huart1, (uint8_t *)text, (uint16_t)strlen(text), LOG_UART_TIMEOUT_MS);
}
