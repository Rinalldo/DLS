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

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

//Maximum allocated byte value for UART and SPI
#define UARTCount 20
#define SPICount 20

//FlagRegister's Flag Definition


#define XCLK				12 //(In MHz)

#if		XCLK == 18
//	uint8_t Prescale = 0;
	uint8_t Reload = 1;
#elif 	XCLK == 12
//	uint8_t Prescale = 0;
	uint8_t Reload = 2;
#elif 	XCLK == 9
//	uint8_t Prescale = 0;
	uint8_t Reload = 3;
#elif 	XCLK == 6
//	uint8_t Prescale = 0;
	uint8_t Reload = 5;
#elif 	XCLK == 4
//	uint8_t Prescale = 0;
	uint8_t Reload = 8;
#elif 	XCLK == 3
//	uint8_t Prescale = 0;
	uint8_t Reload = 11;
#elif 	XCLK == 2
//	uint8_t Prescale = 0;
	uint8_t Reload = 17;
#elif 	XCLK == 1
//	uint8_t Prescale = 0;
	uint8_t Reload = 35;
#endif

//Flag Register
volatile uint16_t FlagRegister;
uint8_t VGABuffer[1280];

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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
  LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_AFIO);
  LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);

  /* System interrupt init*/
  NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);

  /* SysTick_IRQn interrupt configuration */
  NVIC_SetPriority(SysTick_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(),15, 0));

  /** NOJTAG: JTAG-DP Disabled and SW-DP Enabled
  */
  LL_GPIO_AF_Remap_SWJ_NOJTAG();

  /* USER CODE BEGIN Init */

  //Setting Timer Counters to halt during SWD
  DBGMCU->CR |= DBGMCU_CR_DBG_TIM1_STOP |
		  	    DBGMCU_CR_DBG_TIM2_STOP |
				DBGMCU_CR_DBG_TIM3_STOP |
				DBGMCU_CR_DBG_TIM4_STOP;

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  /* USER CODE BEGIN 2 */

  RCC->AHBENR |= RCC_AHBENR_DMA1EN;
  RCC->APB1ENR |= RCC_APB1ENR_I2C1EN |
		  	  	  RCC_APB1ENR_TIM2EN;
  RCC->APB2ENR |= RCC_APB2ENR_IOPBEN |
		  	  	  RCC_APB2ENR_IOPAEN |
		  	  	  RCC_APB2ENR_AFIOEN;

  //Setting GPIOA pins as:	A[7:0](DATA)- FL I/P (Floating)
  //						B8 (SCL) 	- AF O/P (Open-Drain)
  //						B9 (SDA) 	- AF O/P (Open-Drain)
  //						B10 (XCLK) 	- AF O/P (Push-Pull)
  //						B11 (PCLK) 	- FL I/P (Floating)
  //						B2 (LED) 	- GP O/P (Push-Pull)
  GPIOB->CRL &= ~(GPIO_CRL_CNF2_Msk);
  GPIOB->CRL |=  (GPIO_CRL_MODE2_Msk);
  GPIOB->CRH &= ~(GPIO_CRH_CNF10_Msk);
  GPIOB->CRH |=  (GPIO_CRH_CNF8_Msk | GPIO_CRH_CNF9_Msk | GPIO_CRH_CNF10_1 |
				  GPIO_CRH_MODE8_Msk | GPIO_CRH_MODE9_Msk | GPIO_CRH_MODE10_Msk);

  AFIO->EXTICR[2] = AFIO_EXTICR3_EXTI11_PB;
  AFIO->MAPR |= AFIO_MAPR_TIM2_REMAP_1;

  EXTI->IMR = EXTI_IMR_MR11;
  EXTI->RTSR = EXTI_RTSR_TR11;

  TIM2->DIER = TIM_DIER_TDE  |
		  	   TIM_DIER_CC4DE;
  TIM2->CCMR2 = TIM_CCMR2_OC3M_1 |
		  	  	TIM_CCMR2_OC3M_0 |
				TIM_CCMR2_CC4S_0;
  TIM2->CCER = TIM_CCER_CC3E |
		  	   TIM_CCER_CC4E;
  TIM2->PSC = 0;
  TIM2->ARR = Reload;
  TIM2->CCR3 = 0;
  TIM2->CR1 = TIM_CR1_CEN;

  DMA1_Channel7->CNDTR = 1280;
  DMA1_Channel7->CPAR = (uint32_t) & (GPIOA->IDR);
  DMA1_Channel7->CMAR = (uint32_t) & (VGABuffer);
  DMA1_Channel7->CCR = DMA_CCR_PL_1 |
		  	  	  	   DMA_CCR_PL_0 |
					   DMA_CCR_MINC |
					   DMA_CCR_TCIE |
					   DMA_CCR_EN;

//(XXX Inside loop during DMA complete)uint16_t c = __builtin_bswap16(*(uint16_t *)&(a[i]));
//r=(c>>11);
//g=(c>>5)&0x1f;
//b= c & 0x1f;



//  //Enabling IRQs:
//  NVIC_EnableIRQ(DMA1_Channel2_IRQn);
//  NVIC_EnableIRQ(DMA1_Channel3_IRQn);
//  NVIC_EnableIRQ(DMA1_Channel4_IRQn);
//  NVIC_EnableIRQ(DMA1_Channel5_IRQn);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

  while (1)
  {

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
  LL_FLASH_SetLatency(LL_FLASH_LATENCY_2);
  while(LL_FLASH_GetLatency()!= LL_FLASH_LATENCY_2)
  {
  }
  LL_RCC_HSE_Enable();

   /* Wait till HSE is ready */
  while(LL_RCC_HSE_IsReady() != 1)
  {

  }
  LL_RCC_PLL_ConfigDomain_SYS(LL_RCC_PLLSOURCE_HSE_DIV_1, LL_RCC_PLL_MUL_9);
  LL_RCC_PLL_Enable();

   /* Wait till PLL is ready */
  while(LL_RCC_PLL_IsReady() != 1)
  {

  }
  LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
  LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_2);
  LL_RCC_SetAPB2Prescaler(LL_RCC_APB2_DIV_1);
  LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_PLL);

   /* Wait till System clock is ready */
  while(LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_PLL)
  {

  }
  LL_Init1msTick(72000000);
  LL_SetSystemCoreClock(72000000);
}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_GPIOD);
  LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_GPIOA);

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
