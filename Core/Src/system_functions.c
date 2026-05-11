#include "main.h"
#include "system_functions.h"
#include "usart.h"
#include <stdarg.h>
#include <string.h>


// microsecond delay using hardware timer
#ifdef microsecond_timer
void usDelay(uint32_t us)
{
	uint32_t startTick  = __HAL_TIM_GET_COUNTER(&microsecond_timer);
	uint32_t elapsed=0;

	while (elapsed < us)
	{
		uint32_t current = __HAL_TIM_GET_COUNTER(&microsecond_timer);
		elapsed = current - startTick; // Handles overflow naturally (uint16_t arithmetic)
	}

}
#endif	//microsecond_timer

// millisecond delay using hardware timer
#ifdef milisecond_timer
void msDelay(uint32_t us)
{
	uint32_t startTick  = __HAL_TIM_GET_COUNTER(&milisecond_timer);

	uint32_t elapsed=0;

	while (elapsed < us)
	{
		uint32_t current = __HAL_TIM_GET_COUNTER(&microsecond_timer);
		elapsed = current - startTick; // Handles overflow naturally (uint16_t arithmetic)
	}
}
#endif //milisecond_timer




#define UART_BUFFER_SIZE				128
char buffer[UART_BUFFER_SIZE];


uint8_t debug_print(const char* format, ...)
{
	uint8_t result = 0;
	va_list ap;
	va_start( ap, format);

	result = vsnprintf(buffer, UART_BUFFER_SIZE-1,format, ap);
	if (result) { HAL_UART_Transmit(&DBG_UART,(const uint8_t *)buffer,result,100);	 }
	return result;
}



/*
 * convert string to int
 */
int stringToInt(char *str)
{
    if (!str) return 0;

    /* skip leading whitespace */
    while (*str == ' ' || *str == '\t' ) str++;

    int sign = 1;
    if (*str == '+' || *str == '-') {
        if (*str == '-') sign = -1;
        str++;
    }

    int sum = 0;

    while (*str >= '0' && *str <= '9') {
        sum = sum * 10 + (*str - '0');
        str++;
    }

    return sign * sum;
}



// CRC32 calculation
uint32_t crc32b(unsigned char *message, int start, int len)
{
   int i, j;
   uint32_t byte, crc, mask;

   i = 0;
   crc = 0xFFFFFFFF;
   for (i = 0; i < len; i++)
   {
	  byte = message[i + start];            // Get next byte.
//      PrintChar(byte);// debug only
	  crc = crc ^ byte;
	  for (j = 7; j >= 0; j--)
	  {    // Do eight times.
		 mask = -(crc & 1);
		 crc = (crc >> 1) ^ (0xEDB88320 & mask);
	  }
   }
   return ~crc;
}



// find needle in haystack memory area
void* memmem(const void* haystack, size_t haystack_len, const void* needle, size_t needle_len)
{
    if (needle_len == 0) return (void*)haystack;
    if (haystack_len < needle_len) return NULL;

    const uint8_t* h = (const uint8_t*)haystack;
    const uint8_t* n = (const uint8_t*)needle;

    for (size_t i = 0; i <= haystack_len - needle_len; i++)
    {
        if (h[i] == n[0] && memcmp(&h[i], n, needle_len) == 0) { return (void*)&h[i]; }
    }
    return NULL;
}



// Помощна функция за превръщане на HEX символ в число
char hex_to_char(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return 0;
}




