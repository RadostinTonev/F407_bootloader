#include "flash.h"
#include <string.h>
#include "stm32f4xx_hal_flash_ex.h"
#include "usart.h"
#include "iwdg.h"
#include "string.h"
#include "stdio.h"
#include "stdarg.h"

/********************/
size_t flashSectorSize(flashsector_t sector)
{
    if (sector <= 3)
        return 16 * 1024;
    else if (sector == 4)
        return 64 * 1024;
    else if (sector >= 5 && sector <= 11)
        return 128 * 1024;
    return 0;
}

/********************/
uint32_t flashSectorStartAddr(flashsector_t sector)
{
    uint32_t address = FLASH_BASE;
    while (sector > 0)
    {
        --sector;
        address += flashSectorSize(sector);
    }
    return address;
}

/********************/
uint32_t flashSectorEndAddr(flashsector_t sector)
{
    return flashSectorStartAddr(sector + 1);
}

/********************/
flashsector_t flashSectorAt(uint32_t address)
{
    flashsector_t sector = 0;
    while (address >= flashSectorEndAddr(sector))
        ++sector;
    return sector;
}

/**
 * @brief Wait for the flash operation to finish.
 */
#define flashWaitWhileBusy() { while (FLASH->SR & FLASH_SR_BSY) {} }


/**
 * @brief Lock the flash memory for write access.
 */
HAL_StatusTypeDef flashCompare(uint32_t address, const char* buffer, size_t size)
{
    /* For efficiency, compare flashdata_t values as much as possible,
     * then, fallback to byte per byte comparison. */
	

	
    while (size >= sizeof(flashdata_t))
    {
        if (*(volatile flashdata_t*)address != *(flashdata_t*)buffer)
            return HAL_ERROR;
        address += sizeof(flashdata_t);
        buffer += sizeof(flashdata_t);
        size -= sizeof(flashdata_t);
    }
    while (size > 0)
    {
        if (*(volatile char*)address != *buffer)
            return HAL_ERROR;
        ++address;
        ++buffer;
        --size;
    }
    return HAL_OK;
}

//////////////////////////////////////////////////////
// return 1 if flash is empty
/////////////////////////////////////////////////////
uint8_t flashIsEmpty(uint32_t address, uint32_t size)
{
	uint32_t i=0;
	size=size/4;

	while (i<size)
	 {
		 if (((uint32_t *)address)[i]!=0xFFFFFFFF) return 0;
		 i++;
	 }
	 return 1;
}


/********************/
int flashRead(uint32_t address, uint8_t *buffer, size_t size)
{
	if (address < 0x08000000 ) { return HAL_ERROR; }
	if (buffer < (uint8_t *)0x10000000 ) { return HAL_ERROR; }

	memcpy(buffer, (char*)address, size);
    return HAL_OK;
}

HAL_StatusTypeDef flashWrite(uint32_t address, const uint8_t* buffer, size_t size)
{
    /* For efficiency, compare flashdata_t values as much as possible,
     * then, fallback to byte per byte comparison. */
	uint32_t i;
	HAL_StatusTypeDef status;
	uint8_t numbers_of_retry;

	
#if 1
//	a=snprintf((char *)buffer,UART_BUFFER_SIZE-1,"Start coping from 0x%x to 0x%x size:0x%x\r\n",address,(uint32_t)buffer,size);
//	HAL_UART_Transmit(&huart1, (uint8_t*)buffer,a,1000);

	HAL_IWDG_Refresh(&hiwdg);

	HAL_FLASH_Unlock();
	for(i=0; i<size; i++)
	{
		status=HAL_ERROR;
		numbers_of_retry=3;
		
		while(numbers_of_retry)
		{	
			status=HAL_FLASH_Program(FLASH_TYPEPROGRAM_BYTE,address+i , *(buffer+i));
			if (status==HAL_OK) break;
			else{
				__HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR |
						FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);
			}
			numbers_of_retry--;
		}
		if (status!=HAL_OK) break;
		if (!(i%0x1000))
			{
//				a=snprintf((char *)buffer,UART_BUFFER_SIZE-1,"copy to 0x%x\r\n",address+i);
//				HAL_UART_Transmit(&huart1, (uint8_t*)buffer,a,1000);
				HAL_IWDG_Refresh(&hiwdg);		
			}
	}
	HAL_FLASH_Lock();
	return status;
#else

//	проблема:
//	    Пойнтер аритметика: Използвате *(buffer+i) при запис на DOUBLEWORD. Тъй като buffer е char*, това подава само 1 байт (8 бита), а функцията очаква 64-битова стойност. Това ще доведе до запис на "боклук" от паметта.
//	    Корупция на данни: Използвате buffer (източника на данни) за snprintf. Така вие презаписвате собствените си данни, които се опитвате да запишете във флаша!
	
	for(uint32_t i=0; (i+sizeof(uint64_t))<=size; i=i+sizeof(uint64_t))
	{

		HAL_FLASH_Unlock();
		for(status=HAL_ERROR,numbers_of_retry=3;((status!=HAL_OK)&&(numbers_of_retry));numbers_of_retry--)
		{	
			status=HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD,address+i , *(buffer+i));
			d("wr %x:%x status:%d",address+i, *(buffer+i),status);
		}		
		HAL_FLASH_Lock();		
		if (status!=HAL_OK) return status;	
	
	}
	
	for(uint32_t i=0 ; i<sizeof(uint64_t); i++)
	{
		HAL_FLASH_Unlock();
		for(status=HAL_ERROR,numbers_of_retry=3;((status!=HAL_OK)&&(numbers_of_retry));numbers_of_retry--)
		{	
			status=HAL_FLASH_Program(FLASH_TYPEPROGRAM_BYTE,address+size-i , *(buffer+size-i));
			
		}			
		HAL_FLASH_Lock();
		if (status!=HAL_OK) return status;	
		
	}
    return HAL_OK;
	 
#endif	 
	 
}




HAL_StatusTypeDef flashErase(flashaddr_t address, size_t size)
{
	uint8_t start_sector = flashSectorAt(address);	
	uint8_t end_sector= flashSectorAt(address+size);
	uint32_t rezult;
	


	FLASH_EraseInitTypeDef EraseInitStruct;
	EraseInitStruct.TypeErase = FLASH_TYPEERASE_SECTORS;
	EraseInitStruct.VoltageRange = FLASH_VOLTAGE_RANGE_3;
	EraseInitStruct.Sector = start_sector;
	EraseInitStruct.NbSectors = end_sector - start_sector +1;
	
//	size=snprintf(buffer,UART_BUFFER_SIZE-1,"Erase sect %d to %d\r\n",start_sector,end_sector);
//	HAL_UART_Transmit(&huart1, (uint8_t*)buffer,size,1000);
	HAL_IWDG_Refresh(&hiwdg);
	
	uint32_t sectorError = 0;
	uint8_t retries = 3;
	rezult= HAL_OK;
	while (retries > 0) {

		HAL_FLASH_Unlock();
		__HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR |
								   FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);
		if(HAL_FLASHEx_Erase(&EraseInitStruct,&sectorError)!=HAL_OK){	rezult = HAL_FLASH_GetError();}
		HAL_FLASH_Lock();
		if (rezult==HAL_OK) break;
		retries--;
		if (retries) HAL_Delay(50);
	}
	return rezult;
}

