/**
 ** Company: "-----"
 ** Author: Liamachka Feadosi
 ** Created on: 30.11.2025
 **/

#ifndef INC_SD_H_
#define INC_SD_H_

/**************************INCLUDES***********************************/
#include "stm32g4xx_hal.h"
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>

#include "app_fatfs.h"
#include "st7789.h"
/*************************END INCLUDES********************************/

/*************************ENUMERATIONS********************************/

/***********************END ENUMERATIONS******************************/

/***************************STRUCTS***********************************/
typedef struct
{
  volatile uint8_t type; // Card type
} SD_Info_t;
/*************************END STRUCTS*********************************/

/**************************DEFINES************************************/
#define SD_CS_GPIO_PORT   GPIOB
#define SD_CS_PIN         GPIO_PIN_12
#define SD_LED_PORT       GPIOC
#define SD_LED_PIN        GPIO_PIN_6
#define SD_SS_SELECT()    HAL_GPIO_WritePin(SD_CS_GPIO_PORT, SD_CS_PIN, GPIO_PIN_RESET)
#define SD_SS_DESELECT()  HAL_GPIO_WritePin(SD_CS_GPIO_PORT, SD_CS_PIN, GPIO_PIN_SET)
#define SD_LED_ON()       HAL_GPIO_WritePin(SD_LED_PORT, SD_LED_PIN, GPIO_PIN_SET)
#define SD_LED_OFF()      HAL_GPIO_WritePin(SD_LED_PORT, SD_LED_PIN, GPIO_PIN_RESET)
//------------------------------------------------
/* Card type flags (CardType) */
#define SD_CT_MMC   0x01            // MMC ver 3
#define SD_CT_SD1   0x02            // SD ver 1
#define SD_CT_SD2   0x04            // SD ver 2
#define SD_CT_SDC   (CT_SD1|CT_SD2) // SD
#define SD_CT_BLOCK 0x08            // Block addressing */
//------------------------------------------------
/* Definitions for MMC/SDC command */
#define SD_CMD0   (0x40+0)  // GO_IDLE_STATE
#define SD_CMD1   (0x40+1)  // SEND_OP_COND (MMC)
#define SD_ACMD41 (0xC0+41) // SEND_OP_COND (SDC)
#define SD_CMD8   (0x40+8)  // SEND_IF_COND
#define SD_CMD9   (0x40+9)  // SEND_CSD
#define SD_CMD16  (0x40+16) // SET_BLOCKLEN
#define SD_CMD17  (0x40+17) // READ_SINGLE_BLOCK
#define SD_CMD24  (0x40+24) // WRITE_BLOCK
#define SD_CMD55  (0x40+55) // APP_CMD
#define SD_CMD58  (0x40+58) // READ_OCR
/************************END DEFINES**********************************/

/*********************PROTOTYPE FUNCTIONS*****************************/
uint8_t SD_Init(void);
void SD_SPI_SendByte(uint8_t bt);
void SD_SPI_Release(void);
uint8_t SD_SPI_ReceiveByte(void);
uint8_t SD_SPI_WriteRead(uint8_t Byte);
uint8_t SD_ReadBlock(uint8_t *buff, uint32_t lba);
uint8_t SD_WriteBlock(uint8_t *buff, uint32_t lba);
uint8_t SD_SPI_WaitReady(void);

void SD_ReadFile(char *name);
void SD_WriteFile(char *name);
void SD_ReadDirectory(char *dirname);

void DrawBitmapFromSdCard(uint16_t x, uint16_t y, char *s);
/*******************END PROTOTYPE FUNCTIONS***************************/

#endif /* INC_SD_H_ */
