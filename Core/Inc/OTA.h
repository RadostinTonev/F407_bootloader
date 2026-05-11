/*
 * OTA.h
 *
 *  Created on: 30.04.2026 г.
 *      Author: DFG
 */

#ifndef INC_OTA_H_
#define INC_OTA_H_

#include "main.h"
#include "cmsis_gcc.h"
#include "system_functions.h"


///////////////////////////////////////////////////////////
// #define BOOTLOADER = 1 // if you have bootloader
// #define ERROR_LED // for visualization
// define BOOTLOADER_ADDRESS, APPLICATION_ADDRESS, APPLICATION_COPY_ADDRESS
// use application_begin(); //at the beginning of main
// use after_init(); // after initialization
/////////////////////////////////////////////////////////////


#define BOOTLOADER 								1

#define IDENTIFICATION_STRING_SIZE		4
extern uint8_t identification_string[IDENTIFICATION_STRING_SIZE];


#define BOOTLOADER_STATE_SIZE						4
#define BOOTLOADER_ADDRESS 						0x08000000
#define APPLICATION_ADDRESS 						0x08008000  //???????????????????????
//#define APPLICATION_MIN_SIZE 					0x00008000  // ?????????????????
#define APPLICATION_COPY_ADDRESS 				0x08040000
#define APPLICATION_COPY_END_ADDRESS 			0x0807FFFF  /////////////
#define BOOTLOADER_STATE_ADDRESS			 		APPLICATION_COPY_ADDRESS
#define APPLICATION_COPY_MAX_SIZE 				(APPLICATION_COPY_END_ADDRESS - APPLICATION_COPY_ADDRESS)

#define DEFAULT_ADDRESS_FOR_NEW_FIRMWARE 		APPLICATION_COPY_ADDRESS

#define PROGRAM_VECTOR_TABLE 					((uint32_t *)APPLICATION_ADDRESS)

typedef struct __attribute__((packed)){
	uint32_t update_state;
	uint32_t start_address;
	uint32_t size;
	uint32_t crc;
}frm_update_settings_t;


uint32_t crc32b(unsigned char *message, int start, int len);

static inline void jump_to_application(void)
{
	HAL_RCC_DeInit();
	__disable_irq();
	SysTick->CTRL = 0;
	SysTick->LOAD = 0;
	SysTick->VAL = 0;
	for (uint8_t i = 0; i < 8; i++)
	{
		NVIC->ICER[i] = 0xFFFFFFFF; // Disable interrupts
		NVIC->ICPR[i] = 0xFFFFFFFF; // Clear pending status
	}
	static void (*go_to_app)(void) = 0;
	go_to_app = (void (*)(void))(PROGRAM_VECTOR_TABLE[1]);
	SCB->VTOR = APPLICATION_ADDRESS;
	__set_MSP(PROGRAM_VECTOR_TABLE[0]);
	__set_PSP(PROGRAM_VECTOR_TABLE[0]);

	go_to_app();
}

static inline void application_begin(void)
{
#if BOOTLOADER == 1
	__disable_irq();
	SCB->VTOR = APPLICATION_ADDRESS;
	__DSB(); // Data Synchronization Barrier
	__ISB(); // Instruction Synchronization Barrier
//	__enable_irq();
#endif
}

static inline void after_init(void)
{
#if BOOTLOADER == 1
	uint32_t check_for_base_address=SCB->VTOR ;
	if (check_for_base_address != APPLICATION_ADDRESS)
	{
		// start without bootloader
		d("No bootloader");
#ifdef	ERROR_LED
		Set_LED(ERROR_LED,1);
#endif

	}

	__enable_irq();
#endif
}


static inline void start_firmware_update(void)
{
#if BOOTLOADER == 1

	__disable_irq();
	HAL_NVIC_SystemReset();
#endif
}

HAL_StatusTypeDef write_state(uint16_t state);

// firmware update states
#define UPDFRM_STATE_START_FLASH_CLEAR			0
#define UPDFRM_STATE_START_COPY					4
#define UPDFRM_STATE_NORMAL_START				8

#define BOOTLOADER_STATE_NEGATIVE_ZERO			1

static inline uint16_t get_frm_updaiting_state(void)
{
	uint16_t state = *(uint16_t *)BOOTLOADER_STATE_ADDRESS;
#if	BOOTLOADER_STATE_NEGATIVE_ZERO==1
	return ~state;
#else
	return state;
#endif
}


static inline HAL_StatusTypeDef set_frm_updaiting_state(uint16_t state)
{
#if	BOOTLOADER_STATE_NEGATIVE_ZERO==1
	state = ~state;
#endif

	return	write_state(state);
}

static inline uint8_t get_frm_state_counter(uint8_t action)
{
	uint8_t counter=0;
	uint16_t state = get_frm_updaiting_state();
	state = state>>(action+1);
	for(int i=0;i<3;i++)
	{
		if (state&1)
		{
			counter++;
			state = state>>1;
		}else{
			break;
		}
	}
	return counter;
}

static inline HAL_StatusTypeDef add_frm_state_counter(uint8_t action)
{
	uint16_t state = get_frm_updaiting_state();
	for(int i=action+1;i<(action+1+3);i++)
	{
		if (state & (1<<i))	{continue;}
		else{state|=(1<<i); break;}
	}
	return set_frm_updaiting_state(state);
}



HAL_StatusTypeDef clear_room_for_new_firmware(uint32_t start_address, uint32_t size);
HAL_StatusTypeDef write_new_firmware_packet(uint32_t dest_address, void *buffer, uint32_t size);
HAL_StatusTypeDef read_new_firmware_packet(uint32_t read_address, void *buffer, uint32_t size);


#endif /* INC_OTA_H_ */
