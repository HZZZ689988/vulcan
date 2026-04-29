/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */
extern UART_HandleTypeDef huart1;

#ifndef APP_ENABLE_LEGACY_STACK
#define APP_ENABLE_LEGACY_STACK 1
#endif

#define APP_CAN_RUNTIME_MODE_DRONECAN           0U
#define APP_CAN_RUNTIME_MODE_LOOPBACK_SELF_TEST 1U

#ifndef APP_CAN_RUNTIME_MODE
#define APP_CAN_RUNTIME_MODE APP_CAN_RUNTIME_MODE_DRONECAN
#endif

#ifndef APP_UART_HEARTBEAT_ENABLE
#define APP_UART_HEARTBEAT_ENABLE 1
#endif

#ifndef APP_UART_HEARTBEAT_PERIOD_MS
#define APP_UART_HEARTBEAT_PERIOD_MS 1000U
#endif

#ifndef APP_GPS_UART_LOG_ENABLE
#define APP_GPS_UART_LOG_ENABLE 1
#endif

#ifndef APP_GPS_UART_LINE_MAX
#define APP_GPS_UART_LINE_MAX 128U
#endif

#ifndef APP_GPS_UART_RX_QUEUE_SIZE
#define APP_GPS_UART_RX_QUEUE_SIZE 512U
#endif

#ifndef APP_GPS_UART_POLL_BYTES
#define APP_GPS_UART_POLL_BYTES 64U
#endif

#ifndef APP_GPS_LOCAL_TIME_OFFSET_HOURS
#define APP_GPS_LOCAL_TIME_OFFSET_HOURS 8U
#endif

#ifndef APP_CH224_ENABLE
#define APP_CH224_ENABLE 1
#endif

#ifndef APP_CH224_REQUEST_VOLTAGE_20V
#define APP_CH224_REQUEST_VOLTAGE_20V 4U
#endif

#ifndef APP_CH224_STATUS_PERIOD_MS
#define APP_CH224_STATUS_PERIOD_MS 1000U
#endif

#ifndef APP_BOOT_PROOF_ENABLE
#define APP_BOOT_PROOF_ENABLE 1
#endif

#ifndef APP_BOOT_PROOF_HOLD_MS
#define APP_BOOT_PROOF_HOLD_MS 2500U
#endif

#ifndef APP_BOOT_PROOF_STEP_MS
#define APP_BOOT_PROOF_STEP_MS 200U
#endif

#ifndef APP_BOOT_PROOF_UART_BAUD
#define APP_BOOT_PROOF_UART_BAUD 115200U
#endif

#ifndef APP_BOOT_PROOF_TAG
#define APP_BOOT_PROOF_TAG "BOOT_PROOF"
#endif

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define Gauge_sta1_Pin GPIO_PIN_0
#define Gauge_sta1_GPIO_Port GPIOC
#define Gauge_sta2_Pin GPIO_PIN_1
#define Gauge_sta2_GPIO_Port GPIOC
#define Gauge_sta3_Pin GPIO_PIN_2
#define Gauge_sta3_GPIO_Port GPIOC
#define Gauge_sta4_Pin GPIO_PIN_3
#define Gauge_sta4_GPIO_Port GPIOC
#define ON_OFF_KEY_Pin GPIO_PIN_0
#define ON_OFF_KEY_GPIO_Port GPIOA
#define RK_DET_1_Pin GPIO_PIN_1
#define RK_DET_1_GPIO_Port GPIOA
#define RK_MCU_UART_RX_Pin GPIO_PIN_2
#define RK_MCU_UART_RX_GPIO_Port GPIOA
#define RK_MCU_UART_TX_Pin GPIO_PIN_3
#define RK_MCU_UART_TX_GPIO_Port GPIOA
#define I_SET_Pin GPIO_PIN_4
#define I_SET_GPIO_Port GPIOA
#define MUC_to_RK_INT_Pin GPIO_PIN_5
#define MUC_to_RK_INT_GPIO_Port GPIOA
#define RK_to_MCU_INT_Pin GPIO_PIN_6
#define RK_to_MCU_INT_GPIO_Port GPIOA
#define Acc_INT_MCU_Pin GPIO_PIN_7
#define Acc_INT_MCU_GPIO_Port GPIOA
#define Temp2_ADC_Pin GPIO_PIN_4
#define Temp2_ADC_GPIO_Port GPIOC
#define Temp1_ADC_Pin GPIO_PIN_5
#define Temp1_ADC_GPIO_Port GPIOC
#define RK_DET_2_Pin GPIO_PIN_0
#define RK_DET_2_GPIO_Port GPIOB
#define Vbus_ADC_Pin GPIO_PIN_1
#define Vbus_ADC_GPIO_Port GPIOB
#define Drone_ON_OFF_CTRL_Pin GPIO_PIN_2
#define Drone_ON_OFF_CTRL_GPIO_Port GPIOB
#define Safe_KEY_Pin GPIO_PIN_10
#define Safe_KEY_GPIO_Port GPIOB
#define Trigger_KEY_Pin GPIO_PIN_11
#define Trigger_KEY_GPIO_Port GPIOB
#define CHG_STAT2_Pin GPIO_PIN_13
#define CHG_STAT2_GPIO_Port GPIOB
#define CHG_STAT1_Pin GPIO_PIN_14
#define CHG_STAT1_GPIO_Port GPIOB
#define CHG_PG_Pin GPIO_PIN_15
#define CHG_PG_GPIO_Port GPIOB
#define Vsys_CTRL_Pin GPIO_PIN_6
#define Vsys_CTRL_GPIO_Port GPIOC
#define P5V_PHE_CTRL_Pin GPIO_PIN_7
#define P5V_PHE_CTRL_GPIO_Port GPIOC
#define RK3562_ON_OFF_Pin GPIO_PIN_8
#define RK3562_ON_OFF_GPIO_Port GPIOC
#define RK_rst_Pin GPIO_PIN_9
#define RK_rst_GPIO_Port GPIOC
#define MCU_UART1_TX_Pin GPIO_PIN_9
#define MCU_UART1_TX_GPIO_Port GPIOA
#define MCU_UART1_RX_Pin GPIO_PIN_10
#define MCU_UART1_RX_GPIO_Port GPIOA
#define MCU_CAN1_RX_Pin GPIO_PIN_11
#define MCU_CAN1_RX_GPIO_Port GPIOA
#define MCU_CAN1_TX_Pin GPIO_PIN_12
#define MCU_CAN1_TX_GPIO_Port GPIOA
#define MCU_GPS_TX_Pin GPIO_PIN_10
#define MCU_GPS_TX_GPIO_Port GPIOC
#define MCU_GPS_RX_Pin GPIO_PIN_11
#define MCU_GPS_RX_GPIO_Port GPIOC
#define Charge_Done_Pin GPIO_PIN_4
#define Charge_Done_GPIO_Port GPIOB
#define Charge_LED_Pin GPIO_PIN_5
#define Charge_LED_GPIO_Port GPIOB
#define IIC_SCL_Pin GPIO_PIN_6
#define IIC_SCL_GPIO_Port GPIOB
#define IIC_SDA_Pin GPIO_PIN_7
#define IIC_SDA_GPIO_Port GPIOB
#define CHG_CE_Pin GPIO_PIN_8
#define CHG_CE_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
