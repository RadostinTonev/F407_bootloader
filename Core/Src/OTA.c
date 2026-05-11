/*
 * OTA.c
 *
 *  Created on: 30.04.2026 г.
 *      Author: DFG
 */

#include "main.h"
#include "OTA.h"
#include "flash.h"
#include "system_functions.h"


uint8_t identification_string[IDENTIFICATION_STRING_SIZE]={0xFF,0xFF,'P','R'};


__attribute__((weak)) uint32_t crc32b(unsigned char *message, int start, int len)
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


/////////////////////////////////////////////////////////////
// clear room for new firmware
/////////////////////////////////////////////////////////////
HAL_StatusTypeDef clear_room_for_new_firmware(uint32_t start_address, uint32_t size)
{
	if ((start_address + size)>APPLICATION_COPY_END_ADDRESS){	 d("New firmware is to big"); 	return HAL_ERROR;}

	if (flashIsEmpty(start_address, size)) return HAL_OK;

	return flashErase(start_address, size);
}


/////////////////////////////////////////////////////////////
// write packet to memory
/////////////////////////////////////////////////////////////
HAL_StatusTypeDef write_new_firmware_packet(uint32_t dest_address, void *buffer, uint32_t size)
{
	if ((dest_address + size)>APPLICATION_COPY_END_ADDRESS){	 d("memory address error"); 	return HAL_ERROR;}
	return flashWrite(dest_address, (uint8_t *) buffer, size);
}

/////////////////////////////////////////////////////////////
// read packet from memory
/////////////////////////////////////////////////////////////
HAL_StatusTypeDef read_new_firmware_packet(uint32_t read_address, void *buffer, uint32_t size)
{
	if ((read_address + size)>APPLICATION_COPY_END_ADDRESS){	 d("memory address error"); 	return HAL_ERROR;}
	return flashRead(read_address, (uint8_t *) buffer, size);
}


/////////////////////////////////////////////////////////////
// write update state to memory
/////////////////////////////////////////////////////////////
HAL_StatusTypeDef write_state(uint16_t state)
{
	return flashWrite((uint32_t )BOOTLOADER_STATE_ADDRESS, (uint8_t *) &state,  sizeof(state));
}
