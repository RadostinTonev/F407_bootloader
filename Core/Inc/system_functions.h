/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    system_functions.h
  * @brief   This file contains all the function prototypes for
  *          the system_functions.c file
  ******************************************************************************
  * 
  *
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __SYSTEMFUNCTIONS_H__
#define __SYSTEMFUNCTIONS_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stdio.h"
#include "time.h"

//#include "lptim.h"

#if __has_include("FreeRTOS.h")
    #include "FreeRTOS.h"
    #include "task.h"
	#include "cmsis_os.h"
    #define USE_FREERTOS_DELAY
#endif



#define DEFAULT_TIMESTAMP		946688400	// 01.01.2000 00:00:00



#define check_bit(var,pos) 	((var) & (1<<(pos)))
#define set_bit(var,pos) 		((var) |= (1<<(pos)))
#define clear_bit(var,pos) 	((var) &= ~(1<<(pos)))
#define toggle_bit(var,pos) 	((var) ^= (1<<(pos)))

#ifdef USE_FREERTOS_DELAY

#define Delay(X) /* Проверяваме дали операционната система е стартирала */	\
					if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) { osDelay(X); }\
					  else { HAL_Delay(X); }

#else

#define Delay(X) HAL_Delay(X)


#endif /* USE_FREERTOS_DELAY */


// Set HCLK to SYSCLK
#define SET_CLOCK_TO_DIV1(X)	RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_HPRE) | RCC_CFGR_HPRE_DIV1; SystemCoreClockUpdate()
// Set HCLK to SYSCLK/2 to reduce power consumption
#define SET_CLOCK_TO_DIV2(X)	RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_HPRE) | RCC_CFGR_HPRE_DIV2; SystemCoreClockUpdate()
// Set HCLK to SYSCLK/4 to reduce power consumption
#define SET_CLOCK_TO_DIV4(X)	RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_HPRE) | RCC_CFGR_HPRE_DIV4; SystemCoreClockUpdate()


// Debug UART
extern UART_HandleTypeDef huart1;
#define DBG_UART						huart1
#define DEBUG_UART_ENABLE				1
#if	DEBUG_UART_ENABLE==1

#define DEBUG_UART_ADD_NEW_LINE			1
#define USEFIFO							1

uint8_t debug_print(const char* format, ...);
void enable_debug_uart(void);
void disable_debug_uart(void);

#if defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 202311L)
/* C23: стандартен начин */
  #define d(fmt, ...) \
    do { \
      if (debug_uart_flag) \
        debug_print((fmt) __VA_OPT__(,) __VA_ARGS__); \
    } while (0)

#elif defined(__GNUC__) || defined(__clang__)
/* GCC/Clang: работи с ##__VA_ARGS__ */
  #define d(fmt, ...)   debug_print((fmt), ##__VA_ARGS__);

#else
/* fallback (не е перфектен без VA_OPT / ## trick) */
  #define d(...) do { if (debug_uart_flag) debug_print(__VA_ARGS__); } while (0)
  /* Забележка: тук трябва да викаш d("x") с поне 1 аргумент — ок е. */
#endif

#endif

// RS485 UART
#define RS485_UART_ENABLE	1
#if RS485_UART_ENABLE==1

#define 	RS485_UART_TX_BUFFER_SIZE		255
#define 	RS485_UART_RX_BUFFER_SIZE		255

extern uint8_t RS485UartReady;
extern uint8_t	rs485_uart_txbuffer[];
extern uint8_t	rs485_uart_rxbuffer[];
extern uint8_t rs485_uart_rx_head;
extern uint8_t rs485_uart_rx_tail;
extern uint8_t rs485_uart_tx_head;
extern uint8_t rs485_uart_tx_tail;
extern uint8_t rs485_uart_tx_send;

#endif

// I2C MASTER
#define I2C_MASTER_ENABLE	0
#if I2C_MASTER_ENABLE==1

#define 	I2C_TX_BUFFER_SIZE					255

extern uint8_t I2C_txbuffer[I2C_TX_BUFFER_SIZE];
extern uint8_t I2C_tx_head;
extern uint8_t I2C_tx_tail;
extern uint8_t I2C_tx_send;

#endif


/* USER CODE END Private defines */

/* USER CODE BEGIN Prototypes */

void usDelay(uint32_t us);
void msDelay(uint32_t ms);
void EmptyErrorFunction(uint8_t);
uint8_t AddToTXBuffer(UART_HandleTypeDef *UartHandle, uint8_t *buffer, uint8_t size);
void SendTXBuffer(UART_HandleTypeDef *UartHandle);
void ReadDBGUart(void);
void ReadRS485Uart(void);
HAL_StatusTypeDef clearFirmwareFlash(void);
uint32_t crc32b(unsigned char *message, int start, int len);
time_t GetRTCTime(void);
HAL_StatusTypeDef SetRTCTime(time_t now);
int stringToInt(char *str);
void* memmem(const void* haystack, size_t haystack_len, const void* needle, size_t needle_len);
uint16_t remove_web_request_specitial_characters(char *src, uint16_t size, char *dest);
char hex_to_char(char c);

/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __USART_H__ */

