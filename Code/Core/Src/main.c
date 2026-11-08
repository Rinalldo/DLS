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

//FlagRegister's Flag Definition

#define ImageWidth 	1280
#define ImageHeight	480

#define XCLK				12 //(In MHz)

//#if		XCLK == 18
////	uint8_t Prescale = 0;
//	uint8_t Reload = 1;
//#elif 	XCLK == 12
//	uint8_t Prescale = 0;
	uint8_t Reload = 2;
//#elif 	XCLK == 9
////	uint8_t Prescale = 0;
//	uint8_t Reload = 3;
//#elif 	XCLK == 6
////	uint8_t Prescale = 0;
//	uint8_t Reload = 5;
//#elif 	XCLK == 4
////	uint8_t Prescale = 0;
//	uint8_t Reload = 8;
//#elif 	XCLK == 3
////	uint8_t Prescale = 0;
//	uint8_t Reload = 11;
//#elif 	XCLK == 2
////	uint8_t Prescale = 0;
//	uint8_t Reload = 17;
//#elif 	XCLK == 1
////	uint8_t Prescale = 0;
//	uint8_t Reload = 35;
//#endif

//Flag Register
#define FrameStart		(1 << 0)
#define RowStart		(1 << 1)
volatile uint16_t FlagRegister;
//uint8_t Image[2400];
uint8_t VGABuffer[ImageWidth * 2];
//uint8_t  ImageBuffer[320/*XXX YET TO DETERMINE*/];
uint8_t ImageByte = 0,ImageBit = 0,BlurCounter = 0,R1,G1,R2,G2,R3,G3;
uint16_t B1,B2,B3;

#define CLKRC			0x11
#define COM7			0x12
#define COM15			0x40
#define COM17			0x42
#define SCALING_XSC		0x70
#define SCALING_DCWCTR	0x72

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

void Delay ()
{
	TIM3->CR1 |= TIM_CR1_CEN;
	while (!(TIM3->SR & TIM_SR_CC1IF));
	TIM3->SR &= ~TIM_SR_CC1IF;
}

void CamWrite (uint8_t SubAddress, uint8_t Data)
{
	Delay();
	GPIOB->BSRR = GPIO_BSRR_BR7;
	Delay();
	GPIOB->BSRR = GPIO_BSRR_BR6;
	Delay();
	uint8_t Address = 0x42;
	for (uint8_t i = 0; i < 9; i++)
	{
		if ((Address & (1 << (7 - i))) || (i == 8)) GPIOB->BSRR = GPIO_BSRR_BS7;
		else GPIOB->BSRR = GPIO_BSRR_BR7;
		Delay();
		GPIOB->BSRR = GPIO_BSRR_BS6;
		Delay();
		GPIOB->BSRR = GPIO_BSRR_BR6;
	}
	for (uint8_t i = 0; i < 9; i++)
	{
		if ((SubAddress & (1 << (7 - i))) || (i == 8)) GPIOB->BSRR = GPIO_BSRR_BS7;
		else GPIOB->BSRR = GPIO_BSRR_BR7;
		Delay();
		GPIOB->BSRR = GPIO_BSRR_BS6;
		Delay();
		GPIOB->BSRR = GPIO_BSRR_BR6;
	}
	for (uint8_t i = 0; i < 9; i++)
	{
		if ((Data & (1 << (7 - i))) || (i == 8)) GPIOB->BSRR = GPIO_BSRR_BS7;
		else GPIOB->BSRR = GPIO_BSRR_BR7;
		Delay();
		GPIOB->BSRR = GPIO_BSRR_BS6;
		Delay();
		GPIOB->BSRR = GPIO_BSRR_BR6;
	}
	Delay();
	GPIOB->BSRR = GPIO_BSRR_BS6;
	Delay();
	GPIOB->BSRR = GPIO_BSRR_BS7;
	Delay();
}

//	CamWriteStart:
//	while (I2C1->SR2 & I2C_SR2_BUSY);
//	I2C1->CR1 |= I2C_CR1_START;
//	while (!(I2C1->SR1 & I2C_SR1_SB));
//	I2C1->DR = 0x42;
//	while (!(I2C1->SR1 & I2C_SR1_AF))
//	{
//		if (I2C1->SR1 & I2C_SR1_BERR)
//		{
//			I2C1->CR1 |= I2C_CR1_STOP;
//			goto CamWriteStart;
//		}
//	}
//	I2C1->SR1 &= ~I2C_SR1_AF;//(void) I2C1->SR2;
////	while (!(I2C1->SR1 & I2C_SR1_TXE));
//	I2C1->DR = Address;
//	while (!(I2C1->SR1 & I2C_SR1_TXE));
//	I2C1->DR = Data;
//	while (!(I2C1->SR1 & I2C_SR1_BTF));
//	I2C1->CR1 |= I2C_CR1_STOP;

void CameraInit ()
{ //(XXX NEED TO ADD CAMWRITEREAD() FOR READING DATA AFTER WRITING TO CHECK IF IT'S RESPONDING & HAVING THE RIGHT DATA)
	//(com3 for downscale settings;href for interrupt delay handling;com14 for downscaling)
	//Prescale = FXCLK/12 = 1MHz
	CamWrite (CLKRC, 0x80 | (5 << 0));
	//ENABLING COLOR BAR TO TEST FOR PCLK & RGB565: (set to VGA)
	CamWrite (COM7, 0x00 | 0x06);
	//RGB565
	CamWrite (COM15, 0xC0 | (1 << 4));
	//enable color bar
	CamWrite (COM17, 0x00 | (1 << 3));
	//Test bar selection 1
	CamWrite (SCALING_XSC, 0x3A | (1 << 7));
//	//QVGA downscaling
//	CamWrite (SCALING_DCWCTR, 0x11 | (1 << 4) | (1 << 0));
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
  RCC->APB1ENR |= //RCC_APB1ENR_I2C1EN |
		  	  	  RCC_APB1ENR_TIM3EN |
		  	  	  RCC_APB1ENR_TIM2EN;
  RCC->APB2ENR |= RCC_APB2ENR_IOPBEN |
		  	  	  RCC_APB2ENR_IOPAEN |
		  	  	  RCC_APB2ENR_AFIOEN;

  //Setting GPIOA pins as:	A[7:0](DATA)- FL I/P (Floating)
  //						B6 (SCL) 	- AF O/P (Open-Drain)
  //						B7 (SDA) 	- AF O/P (Open-Drain)
  //						B10 (XCLK) 	- AF O/P (Push-Pull)
  //						B11 (PCLK) 	- FL I/P (Floating)
  //						B2 (LED) 	- GP O/P (Push-Pull)
  GPIOB->CRL &= ~(GPIO_CRL_CNF2_Msk | GPIO_CRL_CNF6_Msk | GPIO_CRL_CNF7_Msk);
  GPIOB->CRL |=  (GPIO_CRL_MODE2_Msk | GPIO_CRL_MODE6_Msk | GPIO_CRL_MODE7_Msk);
  GPIOB->CRH &= ~(GPIO_CRH_CNF10_Msk);
  GPIOB->CRH |=  (GPIO_CRH_CNF10_1 | GPIO_CRH_MODE10_Msk);

  GPIOB->BSRR = GPIO_BSRR_BS6 | GPIO_BSRR_BS7;

  AFIO->EXTICR[2] = AFIO_EXTICR1_EXTI1_PB |
		  	  	   	AFIO_EXTICR1_EXTI0_PB;
  AFIO->MAPR |= AFIO_MAPR_TIM2_REMAP_1;

  TIM3->ARR = 9;
  TIM3->CCR1 = 9;
  TIM3->PSC = 8;
  TIM3->CCER = TIM_CCER_CC1E;
  TIM3->CR1 = TIM_CR1_OPM;

  CameraInit();
  GPIOB->CRL |=  (GPIO_CRL_CNF6_Msk | GPIO_CRL_CNF7_Msk);

  EXTI->IMR = EXTI_IMR_MR1 |
		  	  EXTI_IMR_MR0;
  EXTI->RTSR = EXTI_RTSR_TR1 |
		  	   EXTI_RTSR_TR0;

  TIM2->DIER = TIM_DIER_TDE  |
		  	   TIM_DIER_CC4DE;
  TIM2->CCMR2 = TIM_CCMR2_OC3M_2 |
		  	  	TIM_CCMR2_OC3M_1 |
				TIM_CCMR2_CC4S_0;
  TIM2->CCER = TIM_CCER_CC3E |
		  	   TIM_CCER_CC4E;
  TIM2->PSC = 0;
  TIM2->ARR = Reload;
  TIM2->CCR3 = 1;
  TIM2->CR1 = TIM_CR1_CEN;

  DMA1_Channel6->CNDTR = ImageWidth;
  DMA1_Channel6->CPAR = (uint32_t) & (VGABuffer[ImageWidth]);
  DMA1_Channel6->CMAR = (uint32_t) & (VGABuffer);
  DMA1_Channel6->CCR = DMA_CCR_MEM2MEM |
		  	  	  	   DMA_CCR_PL_1    |
					   DMA_CCR_MINC    |
					   DMA_CCR_PINC;

  DMA1_Channel7->CNDTR = ImageWidth;
  DMA1_Channel7->CPAR = (uint32_t) & (GPIOA->IDR);
  DMA1_Channel7->CMAR = (uint32_t) & (VGABuffer[ImageWidth]);
  DMA1_Channel7->CCR = DMA_CCR_PL_1 |
		  	  	  	   DMA_CCR_PL_0 |
					   DMA_CCR_MINC |
					   DMA_CCR_TCIE;

//  I2C1->CR2 = 0x1010;
//  I2C1->CCR = I2C_CCR_FS   |
//		  	  I2C_CCR_DUTY |
//		  	  (1 << I2C_CCR_CCR_Pos);
//  I2C1->TRISE = (3 << I2C_TRISE_TRISE_Pos);
//  I2C1->CR1 = I2C_CR1_PE;

//  //Enabling IRQs:
  NVIC_EnableIRQ(EXTI0_IRQn);
  NVIC_EnableIRQ(EXTI1_IRQn);
  NVIC_EnableIRQ(DMA1_Channel7_IRQn);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

  //XXX CHANGE FRAMESTART FROM BEING SET BY VS GOING HIGH TO:
  //	WHEN VS GOES HIGH, SET A TIMER THAT COUNTS ~(20-30) CLOCKS BEFORE 1ST HREF. UPON COMPLETION, THE TIMER SETS FRAMESTART
  while (!(FlagRegister & FrameStart));//change to if when adding this to loop
  uint16_t RowCount = 0;
  while (RowCount != ImageHeight)
  {
	  while (!(FlagRegister & RowStart));
	  while (FlagRegister & RowStart);
	  //Edge detection comes here:
//	  if (RowCount != 0)/*Only begin after the first row ia sent by dma6*/;
	  RowCount++;
  }
  FlagRegister &= ~FrameStart;
  while (1)
  {
//	  if (FlagRegister & ProcessBegin)
//	  {
//		  for (uint8_t i = 0; i < 1278; i += 2)
//		  {
//			  B1 = __builtin_bswap16(*(uint16_t *) & (VGABuffer[i]));
//			  G1 = (B1 >> 5) & 0x2F;
//			  R1 = (B1 >> 11);
//			  B1 &= 0x001F;
//			  B2 = __builtin_bswap16(*(uint16_t *) & (VGABuffer[i + 2]));
//			  G2 = (B2 >> 5) & 0x2F;
//			  R2 = (B2 >> 11);
//			  B2 &= 0x001F;
//			  B3 = __builtin_bswap16(*(uint16_t *) & (VGABuffer[i + 1280]));
//			  G3 = (B3 >> 5) & 0x2F;
//			  R3 = (B3 >> 11);
//			  B3 &= 0x001F;
//
//			  if 	  ((R1 > (R2 + Threshold)) || (R2 > (R1 + Threshold))) ImageBuffer[ImageByte] |= (1 << ImageBit);
//			  else if ((G1 > (G2 + Threshold)) || (G2 > (G1 + Threshold))) ImageBuffer[ImageByte] |= (1 << ImageBit);
//			  else if ((B1 > (B2 + Threshold)) || (B2 > (B1 + Threshold))) ImageBuffer[ImageByte] |= (1 << ImageBit);
//			  else if ((R1 > (R3 + Threshold)) || (R3 > (R1 + Threshold))) ImageBuffer[ImageByte] |= (1 << ImageBit);
//			  else if ((G1 > (G3 + Threshold)) || (G3 > (G1 + Threshold))) ImageBuffer[ImageByte] |= (1 << ImageBit);
//			  else if ((B1 > (B3 + Threshold)) || (B3 > (B1 + Threshold))) ImageBuffer[ImageByte] |= (1 << ImageBit);
//
//			  if (ImageBit == 7)
//			  {
//				  ImageBit = 0;
//				  ImageByte++;
//			  }
//			  else ImageBit++;
//		  }
//		  BlurCounter++;
//		  FlagRegister &= ~ProcessBegin;
//	  }
//
//	  if (BlurCounter == 4)//When received 4 Rows of Data bytes
//	  {
//		  BlurCounter = 0;//, ImageBit = 0,ImageByte = 0;
//		  for (uint8_t i = 0; i < 80; i++)
//		  {
//			  uint8_t PixelCount = ((ImageBuffer[i] & 0xF0) +
//					  	  	  	    (ImageBuffer[i + 80] & 0xF0) +
//									(ImageBuffer[i + 160] & 0xF0) +
//									(ImageBuffer[i + 240] & 0xF0)) & 0x0F;
//		  }
//	  }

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
