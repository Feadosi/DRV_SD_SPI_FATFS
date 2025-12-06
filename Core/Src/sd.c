/**
 ** Company: "-----"
 ** Author: Liamachka Feadosi
 ** Created on: 30.11.2025
 **/

/***************************INCLUDES**********************************/
#include "sd.h"
/*************************END INCLUDES********************************/

/**************************VARIABLES**********************************/
/*---------------Extern-------------------*/
extern SPI_HandleTypeDef hspi2;
extern UART_HandleTypeDef huart1;
/*-------------End Extern-----------------*/

/*---------------General------------------*/
SD_Info_t sdInfo;
char str[80]={0};
/*-------------End General----------------*/
/************************END VARIABLES********************************/

/******************PROTOTYPE STATIC FUNCTIONS*************************/
static void SD_Error(void);
static uint8_t SD_Cmd(uint8_t cmd, uint32_t arg);

/****************END PROTOTYPE STATICFUNCTIONS************************/

/**************************FUNCTIONS**********************************/
/** ===========================================
 ** Function name : SD_Init
 ** Description   : Initializes SD card via SPI:
 **                 sets low SPI speed, sends initialization
 **                 clock pulses, determines SD version,
 **                 leaves idle state, reads OCR and card type.
 ** Parameters    : None
 ** Return        : 0 - success, 1 - fail
 ** ============================================*/
uint8_t SD_Init(void)
{
  uint8_t i, cmd;
  uint8_t ocr[4];
  int16_t tmr;
  uint32_t temp;

  HAL_Delay(20); // We wait 20 milliseconds for the voltage to stabilize
  SD_LED_OFF();

  /* Initial  */
  temp = hspi2.Init.BaudRatePrescaler;
  hspi2.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_128; //156.25 kbps
  HAL_SPI_Init(&hspi2);
  SD_SS_DESELECT();

  for (i = 0; i < 10; i++) // 80 impulses (at least 74), datasheet(page 91)
    SD_SPI_Release();

  hspi2.Init.BaudRatePrescaler = temp;
  HAL_SPI_Init(&hspi2);
  SD_SS_SELECT();

  sdInfo.type = 0;
  if (SD_Cmd(SD_CMD0, 0) == 1) // Enter Idle state
  {
    SD_SPI_Release();
    if (SD_Cmd(SD_CMD8, 0x1AA) == 1) // SDv2
    {
      for (i = 0; i < 4; i++) ocr[i] = SD_SPI_ReceiveByte();
      sprintf(str, "OCR: 0x%02X 0x%02X 0x%02X 0x%02X\r\n", ocr[0], ocr[1], ocr[2], ocr[3]);
      HAL_UART_Transmit(&huart1, (uint8_t*) str, strlen(str), 0x1000);

      // Get trailing return value of R7 resp
      if (ocr[2] == 0x01 && ocr[3] == 0xAA) // The card can work at vdd range of 2.7-3.6V
      {
        for (tmr = 12000; tmr && SD_Cmd(SD_ACMD41, 1UL << 30); tmr--); // Wait for leaving idle state (ACMD41 with HCS bit)
        if (tmr && SD_Cmd(SD_CMD58, 0) == 0) // Check CCS bit in the OCR
        {
          for (i = 0; i < 4; i++) ocr[i] = SD_SPI_ReceiveByte();
          sprintf(str, "OCR: 0x%02X 0x%02X 0x%02X 0x%02X\r\n", ocr[0], ocr[1], ocr[2], ocr[3]);
          HAL_UART_Transmit(&huart1, (uint8_t*) str, strlen(str), 0x1000);
          sdInfo.type = (ocr[0] & 0x40) ? SD_CT_SD2 | SD_CT_BLOCK : SD_CT_SD2; // SDv2 (HC or SC)
        }
      }
    }
    else //SDv1 or MMCv3
    {
      if (SD_Cmd(SD_ACMD41, 0) <= 1)
      {
        sdInfo.type = SD_CT_SD1;
        cmd = SD_ACMD41; // SDv1
      }
      else
      {
        sdInfo.type = SD_CT_MMC;
        cmd = SD_CMD1; // MMCv3
      }
      for (tmr = 25000; tmr && SD_Cmd(cmd, 0); tmr--); // Wait for leaving idle state
      if (!tmr || SD_Cmd(SD_CMD16, 512) != 0) // Set R/W block length to 512
        sdInfo.type = 0;
    }
  }
  else
  {
    return 1;
  }

  sprintf(str, "Type SD: 0x%02X\r\n", sdInfo.type);
  HAL_UART_Transmit(&huart1, (uint8_t*) str, strlen(str), 0x1000);
  return 0;
}

/** ===========================================
 ** Function name : SD_SPI_SendByte
 ** Description   : Sends single byte to SD card over SPI.
 ** Parameters    : bt - byte to send
 ** Return        : None
 ** ============================================*/

void SD_SPI_SendByte(uint8_t bt)
{
  SD_SPI_WriteRead(bt);
}

/** ===========================================
 ** Function name : SD_SPI_Release
 ** Description   : Sends 0xFF to SD card (idle clock),
 **                 used to release SPI bus or skip CRC.
 ** Parameters    : None
 ** Return        : None
 ** ============================================*/

void SD_SPI_Release(void)
{
  SD_SPI_WriteRead(0xFF);
}

/** ===========================================
 ** Function name : SD_SPI_ReceiveByte
 ** Description   : Receives a single byte from SD card.
 ** Parameters    : None
 ** Return        : Byte read from SPI
 ** ============================================*/

uint8_t SD_SPI_ReceiveByte(void)
{
  uint8_t bt = SD_SPI_WriteRead(0xFF);
  return bt;
}

/** ===========================================
 ** Function name : SD_SPI_WriteRead
 ** Description   : Full-duplex SPI transfer: writes one byte
 **                 and reads received byte. Handles SPI errors.
 ** Parameters    : byte - byte to send
 ** Return        : Received byte
 ** ============================================*/

uint8_t SD_SPI_WriteRead(uint8_t byte)
{
  uint8_t rcvdByte = 0;
  if (HAL_SPI_TransmitReceive(&hspi2, (uint8_t*) &byte, (uint8_t*) &rcvdByte, 1, 0x1000) != HAL_OK)
  {
    SD_Error();
  }
  return rcvdByte;
}

/** ===========================================
 ** Function name : SD_Cmd
 ** Description   : Sends command packet to SD card (CMD or ACMD).
 **                 Handles CMD55 prefix for ACMD, waits for response.
 ** Parameters    : cmd - SD command number
 **                 arg - 32-bit argument for command
 ** Return        : Response byte (R1)
 ** ============================================*/

static uint8_t SD_Cmd(uint8_t cmd, uint32_t arg)
{
  uint8_t n, res;

  // ACMD<n> is the command sequense of CMD55-CMD<n>
  if (cmd & 0x80)
  {
    cmd &= 0x7F;
    res = SD_Cmd(SD_CMD55, 0);
    if (res > 1) return res;
  }

  // Select the card
  SD_SS_DESELECT();
  SD_SPI_ReceiveByte();
  SD_SS_SELECT();
  SD_SPI_ReceiveByte();

  // Send a command packet
  SD_SPI_SendByte(cmd);                   // Start + Command index
  SD_SPI_SendByte((uint8_t) (arg >> 24)); // Argument[31..24]
  SD_SPI_SendByte((uint8_t) (arg >> 16)); // Argument[23..16]
  SD_SPI_SendByte((uint8_t) (arg >> 8));  // Argument[15..8]
  SD_SPI_SendByte((uint8_t) arg);         // Argument[7..0]
  n = 0x01;                               // Dummy CRC + Stop
  if (cmd == SD_CMD0)
  {
    n = 0x95;
  } // Valid CRC for CMD0(0)
  if (cmd == SD_CMD8)
  {
    n = 0x87;
  } // Valid CRC for CMD8(0x1AA)
  SD_SPI_SendByte(n);
  // Receive a command response
  n = 10; // Wait for a valid response in timeout of 10 attempts
  do {
    res = SD_SPI_ReceiveByte();

  } while ((res & 0x80) && --n);

  return res;
}

/** ===========================================
 ** Function name : SD_ReadBlock
 ** Description   : Reads one 512-byte sector from SD card.
 **                 Sends CMD17, waits for data token (0xFE),
 **                 receives 512 bytes and skips CRC.
 ** Parameters    : buff - pointer to 512-byte buffer
 **                 lba  - sector address
 ** Return        : 0 - OK, 5 - error
 ** ============================================*/

uint8_t SD_ReadBlock(uint8_t *buff, uint32_t lba)
{
  uint8_t result;
  uint16_t cnt;
  result = SD_Cmd(SD_CMD17, lba); // CMD17 datasheet pg 50 and 96
  if (result != 0x00) return 5;   // Exit if the result isn't 0x00
  SD_SPI_Release();
  cnt = 0;

  do {                            // Waiting for the block to start
    result = SD_SPI_ReceiveByte();
    cnt++;
  } while ((result != 0xFE) && (cnt < 0xFFFF));

  if (cnt >= 0xFFFF) return 5;

  for (cnt = 0; cnt < 512; cnt++)
    buff[cnt] = SD_SPI_ReceiveByte(); // We receive the bytes of the block from the bus to the buffer

  SD_SPI_Release();               // Skipping the checksum
  SD_SPI_Release();
  return 0;
}

/** ===========================================
 ** Function name : SD_WriteBlock
 ** Description   : Writes one 512-byte sector to SD card.
 **                 Sends CMD24, waits for token,
 **                 transfers 512 bytes and waits for BUSY release.
 ** Parameters    : buff - pointer to 512-byte buffer
 **                 lba  - sector address
 ** Return        : 0 - OK, 6 - error
 ** ============================================*/
uint8_t SD_WriteBlock(uint8_t *buff, uint32_t lba)
{
  uint8_t result;
  uint16_t cnt;

  result = SD_Cmd(SD_CMD24, lba); // CMD24 datasheet(pgs 51 and 97-98)
  if (result != 0x00) return 6;   // Exit if the result isn't 0x00
  SD_SPI_Release();
  SD_SPI_SendByte(0xFE);          // The beginning of the buffer

  for (cnt = 0; cnt < 512; cnt++)
    SD_SPI_SendByte(buff[cnt]);   // Data

  SD_SPI_Release();               // Skipping the checksum
  SD_SPI_Release();
  result = SD_SPI_ReceiveByte();

  if ((result & 0x05) != 0x05)
    return 6;                     // Exit if the result isn't 0x05 (datasheet pg 111)
  cnt = 0;

  do {                            // Waiting for the end of the BUSY state
    result = SD_SPI_ReceiveByte();
    cnt++;
  } while ((result != 0xFF) && (cnt < 0xFFFF));

  if (cnt >= 0xFFFF)
    return 6;

  return 0;
}

/** ===========================================
 ** Function name : SD_SPI_WaitReady
 ** Description   : Waits until SD card releases BUSY state
 **                 (SPI returns 0xFF).
 ** Parameters    : None
 ** Return        : 0xFF - ready, 1 - timeout
 ** ============================================*/
uint8_t SD_SPI_WaitReady(void)
{
  uint8_t res;
  uint16_t cnt;

  cnt = 0;
  do {                            // Waiting for the end of the BUSY state
    res = SD_SPI_ReceiveByte();
    cnt++;
  } while ((res != 0xFF) && (cnt < 0xFFFF));

  if (cnt >= 0xFFFF)
    return 1;

  return res;
}

/** ===========================================
 ** Function name : SD_Error
 ** Description   : Handles SPI/SD errors.
 **                 Turns on LED as error indication.
 ** Parameters    : None
 ** Return        : None
 ** ============================================*/
static void SD_Error(void)
{
  SD_LED_ON();
}

/** ===========================================
 ** Function name : SD_ReadFile
 ** Description   : Reads file from SD card using FatFs.
 **                 Opens file, determines its size,
 **                 sequentially reads chunks (≤512 bytes),
 **                 outputs data via UART.
 ** Parameters    : name - file name to read
 ** Return        : None
 ** ============================================*/
void SD_ReadFile(char *name)
{
  uint16_t i = 0, i1 = 0;
  uint32_t ind = 0;
  uint32_t bytesread;
  uint8_t sect[512];
  FIL MyFile;
  FATFS SDFatFs;

  if (f_mount(&SDFatFs, (TCHAR const*)USERPath, 0) != FR_OK)
  {
    SD_Error();
  }
  else
  {
    if (f_open(&MyFile, name, FA_READ) != FR_OK)
    {
      SD_Error();
    }
    else
    {
      uint32_t f_size = f_size(&MyFile);
      sprintf(str, "fsize: %lu\r\n", (unsigned long) f_size);
      HAL_UART_Transmit(&huart1, (uint8_t*) str, strlen(str), 0x1000);
      ind = 0;

      do {
        if (f_size < 512)
        {
          i1 = f_size;
        }
        else
        {
          i1 = 512;
        }

        f_size -= i1;
        f_lseek(&MyFile, ind);
        f_read(&MyFile, sect, i1, (UINT*) &bytesread);

        for (i = 0; i < bytesread; i++)
        {
          HAL_UART_Transmit(&huart1, sect + i, 1, 0x1000);
        }
        ind += i1;
      }
      while (f_size > 0);

      HAL_UART_Transmit(&huart1, (uint8_t*) "\r\n", 2, 0x1000);
      f_close(&MyFile);
    }
  }
}

/** ===========================================
 ** Function name : SD_WriteFile
 ** Description   : Creates/overwrites file on SD card
 **                 and writes predefined text buffer.
 **                 Uses FatFs f_write(), checks result.
 ** Parameters    : name - file name to create/write
 ** Return        : None
 ** ============================================*/
void SD_WriteFile(char *name)
{
  uint32_t byteswritten;
  FIL MyFile;
  FRESULT res;
  FATFS SDFatFs;
  uint8_t wtext[] = "Selection of VAM is set by the previous address set instruction. If the address set \
      instruction of RAM is not performed before this instruction, the data that has been read \
      first is invalid, as the direction ofAC is not yet determined. If RAM data is read several \
      times without RAM address instructions set before, read operation, the correct RAM \
      data can be obtained from the second. But the first data would be incorrect, as there is \
      no time margin to transfer RAM data. In case of DDRAM read operation The…";

  if (f_mount(&SDFatFs, (TCHAR const*) USERPath, 0) != FR_OK)
  {
    SD_Error();
  }
  else
  {
    if (f_open(&MyFile, name, FA_CREATE_ALWAYS | FA_WRITE) != FR_OK)
    {
      SD_Error();
    }
    else
    {
      res = f_write(&MyFile, wtext, sizeof(wtext), (void*) &byteswritten);
      if ((byteswritten == 0) || (res != FR_OK))
      {
        SD_Error();
      }
      f_close(&MyFile);
    }
  }
}

/** ===========================================
 ** Function name : SD_ReadDirectory
 ** Description   : Reads contents of directory on SD card:
 **                 lists files/subdirectories via UART,
 **                 prints FAT volume info (free space,
 **                 sector count, cluster size).
 ** Parameters    : dirname - directory path
 ** Return        : None
 ** ============================================*/

void SD_ReadDirectory(char *dirname)
{
  uint8_t result;
  FILINFO fileInfo;
  char *fn;
  DIR dir;
  DWORD fre_clust, fre_sect, tot_sect;
  FATFS *fs;
  FATFS SDFatFs;

  if (f_mount(&SDFatFs, (TCHAR const*) USERPath, 0) != FR_OK)
  {
    SD_Error();
  }
  else
  {
    result = f_opendir(&dir, dirname);
    if (result == FR_OK)
    {
      while (1)
      {
        result = f_readdir(&dir, &fileInfo);
        if (result == FR_OK && fileInfo.fname[0])
        {
          fn = fileInfo.fname;
          if (strlen(fn)) HAL_UART_Transmit(&huart1, (uint8_t*) fn, strlen(fn), 0x1000);
          else HAL_UART_Transmit(&huart1, (uint8_t*) fileInfo.fname, strlen((char*) fileInfo.fname), 0x1000);
          if (fileInfo.fattrib & AM_DIR)
          {
            HAL_UART_Transmit(&huart1, (uint8_t*) " [DIR]", 7, 0x1000);
          }
        }
        else break;
        HAL_UART_Transmit(&huart1,(uint8_t*)"\r\n",2,0x1000);
      }

      f_getfree("/", &fre_clust, &fs);
      sprintf(str, "fre_clust: %lu\r\n", fre_clust);
      HAL_UART_Transmit(&huart1, (uint8_t*) str, strlen(str), 0x1000);
      sprintf(str, "n_fatent: %lu\r\n", fs->n_fatent);
      HAL_UART_Transmit(&huart1, (uint8_t*) str, strlen(str), 0x1000);
      sprintf(str, "fs_csize: %d\r\n", fs->csize);
      HAL_UART_Transmit(&huart1, (uint8_t*) str, strlen(str), 0x1000);
      tot_sect = (fs->n_fatent - 2) * fs->csize;
      sprintf(str, "tot_sect: %lu\r\n", tot_sect);
      HAL_UART_Transmit(&huart1, (uint8_t*) str, strlen(str), 0x1000);
      fre_sect = fre_clust * fs->csize;
      sprintf(str, "fre_sect: %lu\r\n", fre_sect);
      HAL_UART_Transmit(&huart1, (uint8_t*) str, strlen(str), 0x1000);
      sprintf(str, "%lu KB total drive space.\r\n%lu KB available.\r\n", fre_sect / 2, tot_sect / 2);
      HAL_UART_Transmit(&huart1, (uint8_t*) str, strlen(str), 0x1000);
      f_closedir(&dir);
    }
  }
}


/************Test function****************/
void DrawBitmapFromSdCard(uint16_t x, uint16_t y, char *s)
{
  uint16_t i, h;
  uint32_t index = 0, width = 0, height = 0, bitpixel = 0;
  FRESULT res; /* FatFs function common result code */
  uint32_t bytesread;
  uint32_t tmpcolor;
  uint8_t *bufbmp = NULL;
  FIL MyFile;
  FATFS SDFatFs;

  if (f_mount(&SDFatFs, (TCHAR const*)USERPath, 0) != FR_OK)
  {
    SD_Error();
  }
  else
  {
    if (f_open(&MyFile, s, FA_READ) != FR_OK)
    {
      SD_Error();
    }
    else
    {
      bufbmp = (uint8_t*) malloc(100);
      res = f_read(&MyFile, bufbmp, 90, (void*) &bytesread);
      if ((bytesread == 0) || (res != FR_OK))
      {
        SD_Error();
      }
      else
      {
        index = bufbmp[10]; //адрес начала данных в файле
        index |= bufbmp[11] << 8;
        index |= bufbmp[12] << 16;
        index |= bufbmp[13] << 24;
        width = bufbmp[18]; //ширина растра
        width |= bufbmp[19] << 8;
        width |= bufbmp[20] << 16;
        width |= bufbmp[21] << 24;
        height = bufbmp[22]; //высота растра
        height |= bufbmp[23] << 8;
        height |= bufbmp[24] << 16;
        height |= bufbmp[25] << 24;
        bitpixel = bufbmp[28]; //формат пикселя (бит/пиксель)
        bitpixel |= bufbmp[29] << 8;

        for (h = 0; h < height; h++)
        {
          for (i = 0; i < width; i++)
          {
            switch (bitpixel)
            {
              case 24:
                f_lseek(&MyFile, index + ((height - h - 1) * width * 3) + (i * 3));
                res = f_read(&MyFile, bufbmp, 3, (void*) &bytesread);
                if ((bytesread == 0) || (res != FR_OK))
                {
                  SD_Error();
                }
                tmpcolor = bufbmp[0];
                tmpcolor |= bufbmp[1] << 8;
                tmpcolor |= bufbmp[2] << 16;
                break;
              case 32:
                f_lseek(&MyFile, index + ((height - h - 1) * width * 4) + (i * 4));
                res = f_read(&MyFile, bufbmp, 4, (void*) &bytesread);
                if ((bytesread == 0) || (res != FR_OK))
                {
                  SD_Error();
                }
                tmpcolor = bufbmp[0];
                tmpcolor |= bufbmp[1] << 8;
                tmpcolor |= bufbmp[2] << 16;
                break;
            }
            if (((i + x) < width) | ((h + y) < height))
               ST7789_DrawPixel(i + x, h + y, (uint16_t)ST7789_Convert24To16(tmpcolor));
          }
        }
        f_close(&MyFile);
      }
      free(bufbmp);
    }
  }
}

/************************END FUNCTIONS********************************/



