/**
 ** Company: "-----"
 ** Author: Liamachka Feadosi
 ** Created on: 30.10.2025
 **/

/***************************INCLUDES**********************************/
#include "st7789.h"
/*************************END INCLUDES********************************/

/**************************VARIABLES**********************************/
/*---------------Extern-------------------*/
extern SPI_HandleTypeDef hspi1;
extern TIM_HandleTypeDef htim3;
/*-------------End Extern-----------------*/

/*---------------General------------------*/
uint16_t ST7789_Width, ST7789_Height;
/*-------------End General----------------*/
/************************END VARIABLES********************************/

/******************PROTOTYPE STATIC FUNCTIONS*************************/
static void ST7789_ColumnSet(uint16_t ColumnStart, uint16_t ColumnEnd);
static void ST7789_RowSet(uint16_t RowStart, uint16_t RowEnd);
static void ST7789_SwapInt16Values(int16_t *pValue1, int16_t *pValue2);
static void ST7789_DrawLine_Slow(int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t color);
/****************END PROTOTYPE STATICFUNCTIONS************************/

/**************************FUNCTIONS**********************************/
/** ===========================================
 **  Function name : ST7789_Init()
 **  Description   : Initializes the ST7789 controller and panel:
 **                  hardware & software reset, exit sleep, set color
 **                  mode, MADCTL, inversion, clear screen and enable display
 **  Parameters    : Width  - Display width in pixels
 **                  Height - Display height in pixels
 **  Return        : None
 ** ============================================*/
void ST7789_Init(uint16_t Width, uint16_t Height)
{
  ST7789_Width = Width;
  ST7789_Height = Height;

  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);

  ST7789_HardReset();
  ST7789_SoftReset();
  ST7789_SleepModeExit();

  ST7789_ColorModeSet(ST7789_ColorMode_65K | ST7789_ColorMode_16bit);
  HAL_Delay(10);
  ST7789_MemAccessModeSet(0, 0, 0, 0);
  HAL_Delay(10);
  ST7789_InversionMode(1);
  HAL_Delay(10);
  ST7789_FillScreen(0);
  ST7789_SetBL(100);
  ST7789_DisplayPower(1);
  HAL_Delay(100);
}

/** ===========================================
 **  Function name : ST7789_DisplayPower()
 **  Description   : Turns the display on or off.
 **  Parameters    : On - 1 to enable (DISPON), 0 to disable (DISPOFF)
 **  Return        : None
 ** ============================================*/
void ST7789_DisplayPower(ST7789_States_t state)
{
  if(state == ON)
    ST7789_SendCmd(ST7789_Cmd_DISPON);
  else
    ST7789_SendCmd(ST7789_Cmd_DISPOFF);
}

/** ===========================================
 **  Function name : ST7789_SetBL()
 **  Description   : Controls backlight (GPIO or PWM depending on config)
 **  Parameters    : Value - 0..100 percent
 **  Return        : None
 ** ============================================*/
void ST7789_SetBL(uint16_t Value)
{
  if(Value >= 100)
    Value = 99;

#if(ST7789_BLK_PWM_USED)
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, Value);
#else
  if(Value)
    HAL_GPIO_WritePin(ST7789_BLK_GPIO_Port, ST7789_BLK_Pin, GPIO_PIN_SET);
  else
    HAL_GPIO_WritePin(ST7789_BLK_GPIO_Port, ST7789_BLK_Pin, GPIO_PIN_RESET);
#endif
}

/** ===========================================
 **  Function name : ST7789_HardReset()
 **  Description   : Performs a hardware reset toggling RES pin
 **  Parameters    : None
 **  Return        : None
 ** ============================================*/
void ST7789_HardReset(void)
{
  HAL_GPIO_WritePin(ST7789_RES_GPIO_Port, ST7789_RES_Pin, GPIO_PIN_RESET);
  HAL_Delay(10);
  HAL_GPIO_WritePin(ST7789_RES_GPIO_Port, ST7789_RES_Pin, GPIO_PIN_SET);
  HAL_Delay(150);
}

/** ===========================================
 **  Function name : ST7789_SoftReset()
 **  Description   : Issues ST7789 software reset command
 **  Parameters    : None
 **  Return        : None
 ** ============================================*/
void ST7789_SoftReset(void)
{
  ST7789_SendCmd(ST7789_Cmd_SWRESET);
  HAL_Delay(130);
}

/** ===========================================
 **  Function name : ST7789_SendCmd()
 **  Description   : Sends a single-byte command over SPI (DC=0)
 **  Parameters    : Cmd - Command byte
 **  Return        : None
 ** ============================================*/
void ST7789_SendCmd(uint8_t Cmd)
{
  HAL_GPIO_WritePin(ST7789_DC_GPIO_Port, ST7789_DC_Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(ST7789_CS_GPIO_Port, ST7789_CS_Pin, GPIO_PIN_RESET);
  HAL_SPI_Transmit(&hspi1, &Cmd, sizeof(Cmd), HAL_MAX_DELAY);
  HAL_GPIO_WritePin(ST7789_CS_GPIO_Port, ST7789_CS_Pin, GPIO_PIN_SET);
}

/** ===========================================
 **  Function name : ST7789_SendData()
 **  Description   : Sends a single data byte over SPI (DC=1)
 **  Parameters    : Data - Data byte
 **  Return        : None
 ** ============================================*/
void ST7789_SendData(uint8_t Data)
{
  HAL_GPIO_WritePin(ST7789_DC_GPIO_Port, ST7789_DC_Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(ST7789_CS_GPIO_Port, ST7789_CS_Pin, GPIO_PIN_RESET);
  HAL_SPI_Transmit(&hspi1, &Data, sizeof(Data), HAL_MAX_DELAY);
  HAL_GPIO_WritePin(ST7789_CS_GPIO_Port, ST7789_CS_Pin, GPIO_PIN_SET);
}

/** ===========================================
 **  Function name : ST7789_SendData()
 **  Description   : Sends a single data byte over SPI (DC=1)
 **  Parameters    : Data - Data byte
 **  Return        : None
 ** ============================================*/
void ST7789_SendDataWithDMA(uint8_t* Data, uint16_t len)
{
  HAL_GPIO_WritePin(ST7789_DC_GPIO_Port, ST7789_DC_Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(ST7789_CS_GPIO_Port, ST7789_CS_Pin, GPIO_PIN_RESET);
  HAL_SPI_Transmit_DMA(&hspi1, Data, len);
}

/** ===========================================
 **  Function name : ST7789_SleepModeEnter()
 **  Description   : Puts the display into sleep mode
 **  Parameters    : None
 **  Return        : None
 ** ============================================*/
void ST7789_SleepModeEnter(void)
{
  ST7789_SendCmd(ST7789_Cmd_SLPIN);
  HAL_Delay(500);
}

/** ===========================================
 **  Function name : ST7789_SleepModeExit()
 **  Description   : Wakes the display up from sleep mode
 **  Parameters    : None
 **  Return        : None
 ** ============================================*/
void ST7789_SleepModeExit(void)
{
  ST7789_SendCmd(ST7789_Cmd_SLPOUT);
  HAL_Delay(500);
}

/** ===========================================
 **  Function name : ST7789_ColorModeSet()
 **  Description   : Sets the color mode (e.g., 16-bit 65K colors)
 **  Parameters    : ColorMode - Bitfield per ST7789 COLMOD
 **  Return        : None
 ** ============================================*/
void ST7789_ColorModeSet(uint8_t ColorMode)
{
  ST7789_SendCmd(ST7789_Cmd_COLMOD);
  ST7789_SendData(ColorMode & 0x77);
}

/** ===========================================
 **  Function name : ST7789_MemAccessModeSet()
 **  Description   : Configures MADCTL: rotation, mirroring and RGB/BGR
 **  Parameters    : Rotation    - 0..7 orientation preset
 **                  VertMirror  - 0/1 vertical mirror (ML)
 **                  HorizMirror - 0/1 horizontal mirror (MH)
 **                  IsBGR       - 1=BGR order, 0=RGB
 **  Return        : None
 ** ============================================*/
void ST7789_MemAccessModeSet(uint8_t Rotation, uint8_t VertMirror, uint8_t HorizMirror, uint8_t IsBGR)
{
  uint8_t Value;
  Rotation &= 7;

  ST7789_SendCmd(ST7789_Cmd_MADCTL);

  switch (Rotation)
  {
    case 0:
      Value = 0;
      break;
    case 1:
      Value = ST7789_MADCTL_MX;
      break;
    case 2:
      Value = ST7789_MADCTL_MY;
      break;
    case 3:
      Value = ST7789_MADCTL_MX | ST7789_MADCTL_MY;
      break;
    case 4:
      Value = ST7789_MADCTL_MV;
      break;
    case 5:
      Value = ST7789_MADCTL_MV | ST7789_MADCTL_MX;
      break;
    case 6:
      Value = ST7789_MADCTL_MV | ST7789_MADCTL_MY;
      break;
    case 7:
      Value = ST7789_MADCTL_MV | ST7789_MADCTL_MX | ST7789_MADCTL_MY;
      break;
  }

  if(VertMirror)
    Value = ST7789_MADCTL_ML;
  if(HorizMirror)
    Value = ST7789_MADCTL_MH;

  if(IsBGR)
    Value |= ST7789_MADCTL_BGR;

  ST7789_SendData(Value);
}

/** ===========================================
 **  Function name : ST7789_InversionMode()
 **  Description   : Enables or disables display inversion
 **  Parameters    : Mode - 1 to enable, 0 to disable
 **  Return        : None
 ** ============================================*/
void ST7789_InversionMode(uint8_t Mode)
{
  if(Mode)
    ST7789_SendCmd(ST7789_Cmd_INVON);
  else
    ST7789_SendCmd(ST7789_Cmd_INVOFF);
}

/** ===========================================
 **  Function name : ST7789_ColumnSet()
 **  Description   : Sets column address window (CASET), adds panel X offset
 **  Parameters    : ColumnStart - Start column (0-based)
 **                  ColumnEnd   - End column (inclusive, 0-based)
 **  Return        : None
 **  Note          : None
 ** ============================================*/
static void ST7789_ColumnSet(uint16_t ColumnStart, uint16_t ColumnEnd)
{
  if(ColumnStart > ColumnEnd)
    return;
  if(ColumnEnd > ST7789_Width)
    return;

  ColumnStart += ST7789_X_Start;
  ColumnEnd += ST7789_X_Start;

  ST7789_SendCmd(ST7789_Cmd_CASET);
  ST7789_SendData(ColumnStart >> 8);
  ST7789_SendData(ColumnStart & 0xFF);
  ST7789_SendData(ColumnEnd >> 8);
  ST7789_SendData(ColumnEnd & 0xFF);
}

/** ===========================================
 **  Function name : ST7789_RowSet()
 **  Description   : Sets row address window (RASET), adds panel Y offset
 **  Parameters    : RowStart - Start row (0-based)
 **                  RowEnd   - End row (inclusive, 0-based)
 **  Return        : None
 **  Note          : None
 ** ============================================*/
static void ST7789_RowSet(uint16_t RowStart, uint16_t RowEnd)
{
  if(RowStart > RowEnd)
    return;
  if(RowEnd > ST7789_Height)
    return;

  RowStart += ST7789_Y_Start;
  RowEnd += ST7789_Y_Start;

  ST7789_SendCmd(ST7789_Cmd_RASET);
  ST7789_SendData(RowStart >> 8);
  ST7789_SendData(RowStart & 0xFF);
  ST7789_SendData(RowEnd >> 8);
  ST7789_SendData(RowEnd & 0xFF);
}

/** ===========================================
 **  Function name : ST7789_SetWindow()
 **  Description   : Sets the drawing window (column/row address) and
 **                  prepares for subsequent RAM write
 **  Parameters    : x0, y0 - Start coordinates
 **                  x1, y1 - End coordinates (inclusive)
 **  Return        : None
 ** ============================================*/
void ST7789_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
  ST7789_ColumnSet(x0, x1);
  ST7789_RowSet(y0, y1);
  ST7789_SendCmd(ST7789_Cmd_RAMWR);
}

/** ===========================================
 **  Function name : ST7789_RamWrite()
 **  Description   : Writes Len 16-bit pixels to RAM
 **  Parameters    : pBuff - Pointer to pixel(s)
 **                  Len   - Number of pixels to write
 **  Return        : None
 ** ============================================*/
void ST7789_RamWrite(uint16_t *pBuff, uint16_t Len)
{
  while(Len--)
  {
    ST7789_SendData(*pBuff >> 8);
    ST7789_SendData(*pBuff & 0xFF);
  }
}

/** ===========================================
 **  Function name : ST7789_SwapInt16Values()
 **  Description   : Swaps two int16_t values.
 **  Parameters    : pValue1, pValue2 - Pointers to values to swap
 **  Return        : None
 **  Note          : None
 ** ============================================*/
static void ST7789_SwapInt16Values(int16_t *pValue1, int16_t *pValue2)
{
  int16_t TempValue = *pValue1;
  *pValue1 = *pValue2;
  *pValue2 = TempValue;
}

/** ===========================================
 **  Function name : ST7789_DrawLine_Slow()
 **  Description   : Bresenham line drawing for arbitrary slope
 **  Parameters    : x1, y1 - Start point
 **                  x2, y2 - End point
 **                  color  - color
 **  Return        : None
 **  Note          : None
 ** ============================================*/
static void ST7789_DrawLine_Slow(int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t color)
{
  const int16_t deltaX = abs(x2 - x1);
  const int16_t deltaY = abs(y2 - y1);
  const int16_t signX = x1 < x2 ? 1 : -1;
  const int16_t signY = y1 < y2 ? 1 : -1;

  int16_t error = deltaX - deltaY;

  ST7789_DrawPixel(x2, y2, color);

  while(x1 != x2 || y1 != y2) {
    ST7789_DrawPixel(x1, y1, color);
    const int16_t error2 = error * 2;

    if(error2 > -deltaY)
    {
      error -= deltaY;
      x1 += signX;
    }
    if(error2 < deltaX)
    {
      error += deltaX;
      y1 += signY;
    }
  }
}

/** ===========================================
 **  Function name : ST7789_FillScreen()
 **  Description   : Fills entire screen with a solid color
 **  Parameters    : color - 16-bit RGB565 color
 **  Return        : None
 ** ============================================*/
void ST7789_FillScreen(uint16_t color)
{
  ST7789_FillRect(0, 0, ST7789_Width, ST7789_Height, color);
}

/** ===========================================
 **  Function name : ST7789_FillRect()
 **  Description   : Fills a rectangle area with a solid color with clipping
 **  Parameters    : x, y - Top-left corner
 **                  w, h - Width and height
 **                  color - RGB565 color
 **  Return        : None
 ** ============================================*/
void ST7789_FillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color)
{
  if((x >= ST7789_Width) || (y >= ST7789_Height))
    return;
  if((x + w) > ST7789_Width)
    w = ST7789_Width - x;
  if((y + h) > ST7789_Height)
    h = ST7789_Height - y;
  ST7789_SetWindow(x, y, x + w - 1, y + h - 1);
  for(uint32_t i = 0; i < (h * w); i++)
  {
    ST7789_RamWrite(&color, 1);
  }
}

/** ===========================================
 **  Function name : ST7789_DrawRectangle()
 **  Description   : Draws a rectangle outline using 4 lines
 **  Parameters    : x1, y1 - Top-left
 **                  x2, y2 - Bottom-right
 **                  color  - color
 **  Return        : None
 ** ============================================*/
void ST7789_DrawRectangle(int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t color)
{
  ST7789_DrawLine(x1, y1, x1, y2, color);
  ST7789_DrawLine(x2, y1, x2, y2, color);
  ST7789_DrawLine(x1, y1, x2, y1, color);
  ST7789_DrawLine(x1, y2, x2, y2, color);
}

/** ===========================================
 **  Function name : ST7789_DrawRectangleFilled()
 **  Description   : Draws a filled rectangle (auto-swaps coords if needed)
 **  Parameters    : x1, y1 - Corner 1
 **                  x2, y2 - Corner 2
 **                  fillcolor - color
 **  Return        : None
 ** ============================================*/
void ST7789_DrawRectangleFilled(int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t fillcolor)
{
  if(x1 > x2)
    ST7789_SwapInt16Values(&x1, &x2);
  if(y1 > y2)
    ST7789_SwapInt16Values(&y1, &y2);
  ST7789_FillRect(x1, y1, x2 - x1, y2 - y1, fillcolor);
}

/** ===========================================
 **  Function name : ST7789_DrawLine()
 **  Description   : Draws a line. Optimized for vertical/horizontal,
 **                  uses Bresenham for general case
 **  Parameters    : x1, y1 - Start point
 **                  x2, y2 - End point
 **                  color  - RGB565 color
 **  Return        : None
 ** ============================================*/
void ST7789_DrawLine(int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t color)
{
  // Vertical line
  if(x1 == x2)
  {
    if(y1 > y2)
      ST7789_FillRect(x1, y2, 1, y1 - y2 + 1, color);
    else
      ST7789_FillRect(x1, y1, 1, y2 - y1 + 1, color);
    return;
  }

  // Horizontal line
  if(y1 == y2)
  {
    if(x1 > x2)
      ST7789_FillRect(x2, y1, x1 - x2 + 1, 1, color);
    else
      ST7789_FillRect(x1, y1, x2 - x1 + 1, 1, color);
    return;
  }

  ST7789_DrawLine_Slow(x1, y1, x2, y2, color);
}

/** ===========================================
 **  Function name : ST7789_DrawPixel()
 **  Description   : Draws a single pixel at (x,y) with color
 **  Parameters    : x, y   - Coordinates
 **                  color  - color
 **  Return        : None
 ** ============================================*/
void ST7789_DrawPixel(int16_t x, int16_t y, uint16_t color)
{
  if((x < 0) || (x >= ST7789_Width) || (y < 0) || (y >= ST7789_Height))
    return;

  ST7789_SetWindow(x, y, x, y);
  ST7789_RamWrite(&color, 1);
}

/** ===========================================
 **  Function name : ST7789_DrawCircleFilled()
 **  Description   : Draws a filled circle centered at (x0,y0)
 **  Parameters    : x0, y0   - Center
 **                  radius   - Radius in pixels
 **                  fillcolor- fill color
 **  Return        : None
 ** ============================================*/
void ST7789_DrawCircleFilled(int16_t x0, int16_t y0, int16_t radius, uint16_t fillcolor)
{
  int x = 0;
  int y = radius;
  int delta = 1 - 2 * radius;
  int error = 0;

  while(y >= 0)
  {
    ST7789_DrawLine(x0 + x, y0 - y, x0 + x, y0 + y, fillcolor);
    ST7789_DrawLine(x0 - x, y0 - y, x0 - x, y0 + y, fillcolor);
    error = 2 * (delta + y) - 1;

    if(delta < 0 && error <= 0)
    {
      ++x;
      delta += 2 * x + 1;
      continue;
    }

    error = 2 * (delta - x) - 1;

    if(delta > 0 && error > 0)
    {
      --y;
      delta += 1 - 2 * y;
      continue;
    }

    ++x;
    delta += 2 * (x - y);
    --y;
  }
}

/** ===========================================
 **  Function name : ST7789_DrawCircle()
 **  Description   : Draws a circle outline centered at (x0,y0)
 **  Parameters    : x0, y0 - Center
 **                  radius - Radius in pixels
 **                  color  - color
 **  Return        : None
 ** ============================================*/
void ST7789_DrawCircle(int16_t x0, int16_t y0, int16_t radius, uint16_t color)
{
  int x = 0;
  int y = radius;
  int delta = 1 - 2 * radius;
  int error = 0;

  while(y >= 0)
  {
    ST7789_DrawPixel(x0 + x, y0 + y, color);
    ST7789_DrawPixel(x0 + x, y0 - y, color);
    ST7789_DrawPixel(x0 - x, y0 + y, color);
    ST7789_DrawPixel(x0 - x, y0 - y, color);
    error = 2 * (delta + y) - 1;

    if(delta < 0 && error <= 0)
    {
      ++x;
      delta += 2 * x + 1;
      continue;
    }

    error = 2 * (delta - x) - 1;

    if(delta > 0 && error > 0) {
      --y;
      delta += 1 - 2 * y;
      continue;
    }

    ++x;
    delta += 2 * (x - y);
    --y;
  }
}
/************************END FUNCTIONS********************************/
