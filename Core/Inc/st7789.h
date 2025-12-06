/**
 ** Company: "-----"
 ** Author: Liamachka Feadosi
 ** Created on: 30.10.2025
 **/

#ifndef _ST7789_H
#define _ST7789_H

/**************************INCLUDES***********************************/
#include "stm32g4xx_hal.h"
#include <stdlib.h>
/*************************END INCLUDES********************************/

/*************************ENUMERATIONS********************************/
typedef enum
{
  OFF, ON
} ST7789_States_t;
/***********************END ENUMERATIONS******************************/

/***************************STRUCTS***********************************/

/*************************END STRUCTS*********************************/

/**************************DEFINES************************************/
#define ST7789_WIDTH            172u
#define ST7789_HEIGHT           320u
//------------------------------------------------
#define ST7789_BLK_PWM_USED     1u // Turn on the brightness adjustment (1 - PWM, 0 - OFF
//------------------------------------------------
#define ST7789_RGB565(r, g, b)  (((r & 0xF8) << 8) | ((g & 0xFC) << 3) | ((b & 0xF8) >> 3))
#define ST7789_Convert24To16(x) (((x & 0x00f80000) >> 8 ) | ((x & 0x0000fc00) >> 5) |((x & 0x000000f8) >> 3))
//------------------------------------------------
#define ST7789_RES_GPIO_Port    GPIOA
#define ST7789_RES_Pin          GPIO_PIN_1
#define ST7789_DC_GPIO_Port     GPIOA
#define ST7789_DC_Pin           GPIO_PIN_2
#define ST7789_CS_GPIO_Port     GPIOA
#define ST7789_CS_Pin           GPIO_PIN_3
#define ST7789_BLK_GPIO_Port    GPIOA
#define ST7789_BLK_Pin          GPIO_PIN_4
//------------------------------------------------
#define ST7789_ColorMode_65K    0x50
#define ST7789_ColorMode_262K   0x60
#define ST7789_ColorMode_12bit  0x03
#define ST7789_ColorMode_16bit  0x05
#define ST7789_ColorMode_18bit  0x06
#define ST7789_ColorMode_16M    0x07
//------------------------------------------------
#define ST7789_Cmd_SWRESET      0x01
#define ST7789_Cmd_SLPIN        0x10
#define ST7789_Cmd_SLPOUT       0x11
#define ST7789_Cmd_COLMOD       0x3A
#define ST7789_Cmd_PTLON        0x12
#define ST7789_Cmd_NORON        0x13
#define ST7789_Cmd_INVOFF       0x20
#define ST7789_Cmd_INVON        0x21
#define ST7789_Cmd_GAMSET       0x26
#define ST7789_Cmd_DISPOFF      0x28
#define ST7789_Cmd_DISPON       0x29
#define ST7789_Cmd_CASET        0x2A
#define ST7789_Cmd_RASET        0x2B
#define ST7789_Cmd_RAMWR        0x2C
#define ST7789_Cmd_PTLAR        0x30
#define ST7789_Cmd_MADCTL       0x36
#define ST7789_Cmd_MADCTL_MY    0x80
#define ST7789_Cmd_MADCTL_MX    0x40
#define ST7789_Cmd_MADCTL_MV    0x20
#define ST7789_Cmd_MADCTL_ML    0x10
#define ST7789_Cmd_MADCTL_RGB   0x00
#define ST7789_Cmd_RDID1        0xDA
#define ST7789_Cmd_RDID2        0xDB
#define ST7789_Cmd_RDID3        0xDC
#define ST7789_Cmd_RDID4        0xDD
#define ST7789_MADCTL_MY        0x80
#define ST7789_MADCTL_MX        0x40
#define ST7789_MADCTL_MV        0x20
#define ST7789_MADCTL_ML        0x10
#define ST7789_MADCTL_BGR       0x08
#define ST7789_MADCTL_MH        0x04
//------------------------------------------------
#define ST7789_BLACK            0x0000
#define ST7789_BLUE             0x001F
#define ST7789_RED              0xF800
#define ST7789_GREEN            0x07E0
#define ST7789_CYAN             0x07FF
#define ST7789_MAGENTA          0xF81F
#define ST7789_YELLOW           0xFFE0
#define ST7789_WHITE            0xFFFF
//------------------------------------------------
#define ST7789_X_Start          34
#define ST7789_Y_Start          0
/************************END DEFINES**********************************/

/*********************PROTOTYPE FUNCTIONS*****************************/
void ST7789_Init(uint16_t Width, uint16_t Height);
void ST7789_DisplayPower(ST7789_States_t state);
void ST7789_SetBL(uint16_t Value);
void ST7789_HardReset(void);
void ST7789_SoftReset(void);
void ST7789_SendCmd(uint8_t Cmd);
void ST7789_SendData(uint8_t Data);
void ST7789_SendDataWithDMA(uint8_t* Data, uint16_t len);
void ST7789_SleepModeEnter(void);
void ST7789_SleepModeExit(void);
void ST7789_ColorModeSet(uint8_t ColorMode);
void ST7789_MemAccessModeSet(uint8_t Rotation, uint8_t VertMirror, uint8_t HorizMirror, uint8_t IsBGR);
void ST7789_InversionMode(uint8_t Mode);
void ST7789_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
void ST7789_RamWrite(uint16_t *pBuff, uint16_t Len);
void ST7789_FillScreen(uint16_t color);
void ST7789_FillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
void ST7789_DrawRectangle(int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t color);
void ST7789_DrawRectangleFilled(int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t fillcolor);
void ST7789_DrawLine(int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t color);
void ST7789_DrawPixel(int16_t x, int16_t y, uint16_t color);
void ST7789_DrawCircleFilled(int16_t x0, int16_t y0, int16_t radius, uint16_t fillcolor);
void ST7789_DrawCircle(int16_t x0, int16_t y0, int16_t radius, uint16_t color);
/*******************END PROTOTYPE FUNCTIONS***************************/

#endif /* _ST7789_H */
