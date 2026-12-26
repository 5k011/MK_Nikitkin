/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "fatfs.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#ifndef HSEM_ID_0
#define HSEM_ID_0 (0U) /* HW semaphore 0*/
#endif
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

SD_HandleTypeDef hsd1;

/* USER CODE BEGIN PV */
#define BMP_SIZE    30054
#define BMP_HEADER  54 // заголовок файла чтоы скипнуть тип размер и палитру
#define WIDTH       100
#define SQ_X        20    // левый край квадрата
#define SQ_Y        20    // нижний край квадрата
#define SQ_SIDE     60    // сторона квадрата

FATFS fileSystem;
FIL file;
uint8_t image[BMP_SIZE];
uint8_t listbuf[64]; // буфер для  лаб3
char outtext[17]; // буфер для конечного файла, минимум 17 байт
UINT bytes;               // считано или записано за один вызов
uint32_t total;           // всего считано или записано
FRESULT result;
uint32_t sumR, sumG, sumB;
uint8_t avgR, avgG, avgB;
int github_test;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_SDMMC1_SD_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/*Хороший код, одобряю
 * ░░░░░░░░░░░░░░░▄▄
░░░░░░░░░░░░░░▐▓▓▌
░░░░░░░░░░░░░▐▓▓▓▌
░░░░░░░░░░░░▐▓▓▓▓▌
▄▄▄▄▄▄▄▄▄▄▄█▓▓▓▓▓█▄▄▄▄▄▄▄▄▄▄▄
▓▓▓▓▓▓▓▓█░░░░░░░░░░░▓▓▓▓▓▓▓▓▓▌
▓▓▓▓▓▓▓▓█░░░░▓▓▓░░░░▓▓▓▓▓▓▓▓▓▌
▓▓▓▓▓▓▓▓█░░░░▓▓▓░░░░▓█▀▀▀▀▀▀▀
▓▓▓▓▓▓▓▓█░░░░▓▓▓░░░░▓▌
▓▓▓▓▓▓▓▓█░░░░░░░░░░░▓▌
*/

// Запись значений rgb в конечный файл заготовленным текстом
static uint32_t PutStr(char *dst, uint32_t pos, const char *s)
{
  while (*s) dst[pos++] = *s++; // добавить строку в буфер
  return pos; // вернуть новую позицию
}

// добавить значение rgb в буфер
static uint32_t PutNum(char *dst, uint32_t pos, uint8_t v)
{
  if (v >= 100) dst[pos++] = '0' + v / 100; //проверка на сотни
  if (v >= 10)  dst[pos++] = '0' + (v / 10) % 10; //проверка на десятки
  dst[pos++] = '0' + v % 10; // 0 - код символа начала
  return pos; //вернуть новую позицию
}

// чтение BMP целиком блоками по 512 байт
static FRESULT ReadBmp(const char *name)
{
  FRESULT res = f_open(&file, name, FA_READ); //открыть для чтения
  if (res != FR_OK) return res;
  uint32_t total = 0; //сколько уже лежит в image
  while (total < BMP_SIZE)
  {
    UINT chunk = (BMP_SIZE - total > 512) ? 512 : (BMP_SIZE - total); //проверка на остаток как во 2 лабе
    res = f_read(&file, &image[total], chunk, &bytes); //запись значений из файла в image
    if (res != FR_OK) break;
    total += bytes;
  }
  f_close(&file);
  return res;
}

// запись BMP целиком блоками по 512 байт
static FRESULT WriteBmp(const char *name)
{
  FRESULT res = f_open(&file, name, FA_WRITE);
  if (res != FR_OK) return res;
  uint32_t total = 0;
  while (total < BMP_SIZE)
  {
    UINT chunk = (BMP_SIZE - total > 512) ? 512 : (BMP_SIZE - total);
    res = f_write(&file, &image[total], chunk, &bytes);
    if (res != FR_OK) break;
    total += bytes;
  }
  f_close(&file);
  return res;
}

// добавить к суммам все пиксели из image (порядок байт B, G, R)
static void AddSums(void) //складываем пиксели
{
  for (uint32_t i = BMP_HEADER; i < BMP_SIZE; i += 3)
  {
    sumB += image[i];
    sumG += image[i + 1];
    sumR += image[i + 2];
  }
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */
/* USER CODE BEGIN Boot_Mode_Sequence_0 */
  int32_t timeout;
/* USER CODE END Boot_Mode_Sequence_0 */

/* USER CODE BEGIN Boot_Mode_Sequence_1 */
  /* Wait until CPU2 boots and enters in stop mode or timeout*/
  timeout = 0xFFFF;
  while((__HAL_RCC_GET_FLAG(RCC_FLAG_D2CKRDY) != RESET) && (timeout-- > 0));
  if ( timeout < 0 )
  {
  Error_Handler();
  }
/* USER CODE END Boot_Mode_Sequence_1 */
  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();
/* USER CODE BEGIN Boot_Mode_Sequence_2 */
/* When system initialization is finished, Cortex-M7 will release Cortex-M4 by means of
HSEM notification */
/*HW semaphore Clock enable*/
__HAL_RCC_HSEM_CLK_ENABLE();
/*Take HSEM */
HAL_HSEM_FastTake(HSEM_ID_0);
/*Release HSEM in order to notify the CPU2(CM4)*/
HAL_HSEM_Release(HSEM_ID_0,0);
/* wait until CPU2 wakes up from stop mode */
timeout = 0xFFFF;
while((__HAL_RCC_GET_FLAG(RCC_FLAG_D2CKRDY) == RESET) && (timeout-- > 0));
if ( timeout < 0 )
{
Error_Handler();
}
/* USER CODE END Boot_Mode_Sequence_2 */

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_SDMMC1_SD_Init();
  MX_FATFS_Init();
  /* USER CODE BEGIN 2 */
    char *names[4];
    uint8_t cnt = 1;
    uint32_t k, len;

    result = f_mount(&fileSystem, SDPath, 1);

    /* 1. Читаем LAB3.txt и делим по запятым вручную */
    if (result == FR_OK)
      result = f_open(&file, "LAB3.txt", FA_READ);
    if (result == FR_OK)
    {
      result = f_read(&file, listbuf, sizeof(listbuf) - 1, &bytes); // -1 чобы оставить место под \0
      f_close(&file);
      listbuf[bytes] = '\0';

      names[0] = (char*)listbuf;
      for (k = 0; k < bytes; k++)
      {
        if (listbuf[k] == ',')
        {
          listbuf[k] = '\0';                       // конец текущего имени
          if (cnt < 4) names[cnt++] = (char*)&listbuf[k + 1];
        }
        else if (listbuf[k] == '\r' || listbuf[k] == '\n' || listbuf[k] == ' ')
        {
          listbuf[k] = '\0';                       // обрезаем лишние символы
        }
      }
      if (cnt != 4) result = FR_INVALID_NAME;
    }

    /* 2. Суммы по картинкам 1 и 2 */
    sumB = sumG = sumR = 0;
    if (result == FR_OK) result = ReadBmp(names[0]);
    if (result == FR_OK) AddSums();
    if (result == FR_OK) result = ReadBmp(names[1]);
    if (result == FR_OK) AddSums();

    /* 3. Средний цвет: делим на 2 * 10000 пикселей */
    avgB = sumB / 20000; //100*100 2 картинки
    avgG = sumG / 20000;
    avgR = sumR / 20000;

    /* 4. Закрашиваем картинку 3 (имя не трогаем) */
    if (result == FR_OK) result = ReadBmp(names[2]);
    if (result == FR_OK)
    {
      for (uint32_t i = BMP_HEADER; i < BMP_SIZE; i += 3)
      {
        image[i]     = avgB;
        image[i + 1] = avgG;
        image[i + 2] = avgR;
      }
      result = WriteBmp(names[2]);
    }

    /* 5. Текстовый файл со значениями B, G, R */
    if (result == FR_OK)
    {
      len = 0;
      len = PutStr(outtext, len, "B=");
      len = PutNum(outtext, len, avgB);
      len = PutStr(outtext, len, " G=");
      len = PutNum(outtext, len, avgG);
      len = PutStr(outtext, len, " R=");
      len = PutNum(outtext, len, avgR);

      result = f_open(&file, names[3], FA_WRITE | FA_CREATE_ALWAYS);
      if (result == FR_OK)
      {
        result = f_write(&file, outtext, len, &bytes);
        f_close(&file);
      }
    }
    /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
//	error_check = HAL_SD_ReadBlocks(&hsd1, dst, add, 1, timeout);
//	error_check = HAL_SD_WriteBlocks(&hsd1, dst, 32800, 1, timeout);
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Supply configuration update enable
  */
  HAL_PWREx_ConfigSupply(PWR_DIRECT_SMPS_SUPPLY);
  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}
  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 5;
  RCC_OscInitStruct.PLL.PLLN = 192;
  RCC_OscInitStruct.PLL.PLLP = 2;
  RCC_OscInitStruct.PLL.PLLQ = 10;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_2;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief SDMMC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SDMMC1_SD_Init(void)
{

  /* USER CODE BEGIN SDMMC1_Init 0 */

  /* USER CODE END SDMMC1_Init 0 */

  /* USER CODE BEGIN SDMMC1_Init 1 */

  /* USER CODE END SDMMC1_Init 1 */
  hsd1.Instance = SDMMC1;
  hsd1.Init.ClockEdge = SDMMC_CLOCK_EDGE_RISING;
  hsd1.Init.ClockPowerSave = SDMMC_CLOCK_POWER_SAVE_DISABLE;
  hsd1.Init.BusWide = SDMMC_BUS_WIDE_4B;
  hsd1.Init.HardwareFlowControl = SDMMC_HARDWARE_FLOW_CONTROL_DISABLE;
  hsd1.Init.ClockDiv = 9;
  if (HAL_SD_Init(&hsd1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SDMMC1_Init 2 */

  /* USER CODE END SDMMC1_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();

}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
