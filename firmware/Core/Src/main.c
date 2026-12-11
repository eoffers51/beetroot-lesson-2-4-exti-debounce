/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* T03: 1 = debounce on, 0 = the T02 behaviour (for the "without debounce"
   measurement). */
#define DEBOUNCE_ENABLE 1

/* T03, FILL_3: how long PA0 must read "released" without a change before
   the interrupt is enabled again, in milliseconds (lesson 2.4 assignment).
   HAL_GetTick() counts in 1 ms steps (stm32f4xx_hal.c, uwTickFreq). */
#define DEBOUNCE_MS 50

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
/* T02: set in the EXTI callback, tested and cleared in the main loop.
   FILL_1: the keyword for a variable shared between an interrupt and normal
           code (Making Embedded Systems, "Interrupt on a Button Press", p.124;
           BARR-C:2018, rule 1.8). */
volatile uint8_t button_flag = 0;

/* Number of presses the program counted. Global, for Live Expressions. */
uint32_t press_count = 0;

/* T03: 1 while the EXTI0 interrupt is disabled in the NVIC by the callback. */
volatile uint8_t exti_off = 0;

/* T03: HAL_GetTick() value of the last moment PA0 was seen pressed (or of the
   edge that started the debounce). */
volatile uint32_t last_low_tick = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* T02: called by HAL_GPIO_EXTI_IRQHandler() (stm32f4xx_hal_gpio.c) from
   EXTI0_IRQHandler() in stm32f4xx_it.c, in interrupt context. It only records
   that the edge came (Making Embedded Systems, "A Closer Look at the Main
   Loop", p.387); the main loop does the work.
   FILL_2: the pin this program reacts to, written the way MX_GPIO_Init()
           writes it for the button. */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  if (GPIO_Pin == GPIO_PIN_0)
  {
    button_flag = 1;
#if DEBOUNCE_ENABLE
    /* T03: stop listening after the first edge. The interrupt is disabled in
       the NVIC; the EXTI block still sees the bounce edges (see FILL_4/5).
       FILL_1: the HAL call that disables one interrupt in the NVIC, with the
               IRQ number of EXTI line 0 (stm32f4xx_hal_cortex.h; the number's
               name is in MX_GPIO_Init() below). */
    HAL_NVIC_DisableIRQ(EXTI0_IRQn);
    last_low_tick = HAL_GetTick();
    exti_off = 1;
#endif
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

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    /* T02: no debounce yet. One pass for each time the callback set the flag.
       FILL_3: the value that marks the flag as handled. */
    if (button_flag)
    {
      button_flag = 0;
      HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
      press_count++;
    }

#if DEBOUNCE_ENABLE
    /* T03: enable the interrupt again only after PA0 has read "released" for
       DEBOUNCE_MS without a change. No HAL_Delay(): the loop keeps running.
       (Debouncing pattern: Design Patterns for Embedded Systems in C, 3.6.4.3,
       p.145; stable state: The Art of Electronics 3e, 12.1.4, p.832.) */
    if (exti_off)
    {
      /* FILL_2: the level HAL_GPIO_ReadPin() returns while the button is
                 pressed (GPIO_PIN_SET or GPIO_PIN_RESET; your T02 notebook). */
      if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_RESET)
      {
        /* still pressed, or bouncing: start the wait again */
        last_low_tick = HAL_GetTick();
      }
      else if ((HAL_GetTick() - last_low_tick) >= DEBOUNCE_MS)
      {
        /* A bounce edge that came while the interrupt was disabled is still
           remembered in two places (RM0383 10.3.6; PM0214 4.3.2). Clear both,
           in the order you decided, before enabling.
           FILL_4: first clear call.  FILL_5: second clear call. */
        __HAL_GPIO_EXTI_CLEAR_IT(GPIO_PIN_0);
        HAL_NVIC_ClearPendingIRQ(EXTI0_IRQn);
        exti_off = 0;
        HAL_NVIC_EnableIRQ(EXTI0_IRQn);
      }
    }
#endif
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

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);

  /*Configure GPIO pin : PC13 */
  GPIO_InitStruct.Pin = GPIO_PIN_13;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : PA0 */
  GPIO_InitStruct.Pin = GPIO_PIN_0;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI0_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI0_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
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
#ifdef USE_FULL_ASSERT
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
