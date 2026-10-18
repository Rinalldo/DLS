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
#define ValidPacket 	(1 << 0)
#define SPIResponseWait (1 << 1)
#define CRCTransmit 	(1 << 2)
#define TransmitE 		(1 << 3)
#define TransmitF 		(1 << 4)
#define Transmity 		(1 << 5)
#define Transmite 		(1 << 6)

//Flag Register
volatile uint8_t FlagRegister;
//UARTReceiveBuffer is used to receive Data, No. of SPI Rx bytes, and LineFeed
//(Since UART Tx only sends 1 Byte back, no need for Buffer)
uint8_t UARTReceiveBuffer[UARTCount];
//SPIReceiveBuffer is used to receive Response from the SD Card
uint8_t SPIReceiveBuffer[SPICount];
//SPITransmitBuffer is used to Transmit SPI Commands to the SD Card
uint8_t SPITransmitBuffer[SPICount];
//CRC7 registers where CRC7 will be modified for SD Card's specifications
uint8_t TxCRC7, RxCRC7;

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

  //Enabling Clock for DMA1, USART1, SPI1, GPIOA and AFIO
  RCC->AHBENR |= RCC_AHBENR_DMA1EN;
  RCC->APB2ENR |= RCC_APB2ENR_USART1EN |
		  	  	  RCC_APB2ENR_SPI1EN   |
		  	  	  RCC_APB2ENR_IOPAEN   |
		  	  	  RCC_APB2ENR_AFIOEN;

  //Setting GPIOA pins as:	A5 (SCK) 	- AF O/P (Push-Pull)
  //						A6 (MISO) 	- I/P 	 (Floating)
  //						A7 (MOSI) 	- AF O/P (Push-Pull)
  //						A9 (TX) 	- AF O/P (Push-Pull)
  //						A10 (RX) 	- I/P 	 (Floating)
  GPIOA->CRL &= ~(GPIO_CRL_CNF5_0 | GPIO_CRL_CNF7_0);
  GPIOA->CRL |=  (GPIO_CRL_CNF5_1 | GPIO_CRL_MODE5_0 | GPIO_CRL_CNF7_1 | GPIO_CRL_MODE7_0);
  GPIOA->CRH &= ~GPIO_CRH_CNF9_0;
  GPIOA->CRH |=  GPIO_CRH_CNF9_1 | GPIO_CRH_MODE9_0;

  //Setting DMA1 for SPI1-Rx: Memory Address - SPIReceiveBuffer, Very High Priority, Memory Increment, Peripheral - Memory and TC Interrupt Enable
  //(Counter value will be determined by the last value in UARTReceiveBuffer)
  DMA1_Channel2->CMAR = (uint32_t)&(SPIReceiveBuffer);
  DMA1_Channel2->CPAR = (uint32_t)&(SPI1->DR);
  DMA1_Channel2->CCR |= DMA_CCR_PL_1 |
		  	  	  	    DMA_CCR_PL_0 |
						DMA_CCR_MINC |
						DMA_CCR_TCIE;

  //Setting DMA1 for SPI1-Tx: Memory Address - SPITransmitBuffer, Very High Priority, Memory Increment, Memory - Peripheral and TC Interrupt Enable
  //(Counter value will be determined by the index value of '\n' in UARTReceiverBuffer)
  DMA1_Channel3->CMAR = (uint32_t)&(SPITransmitBuffer);
  DMA1_Channel3->CPAR = (uint32_t)&(SPI1->DR);
  DMA1_Channel3->CCR |= DMA_CCR_PL_1 |
		  	  	  	    DMA_CCR_PL_0 |
						DMA_CCR_MINC |
						DMA_CCR_DIR  |
						DMA_CCR_TCIE;

  //Setting DMA1 for USART1-Rx: Memory Address - UARTReceiveBuffer, Counter value - UARTCount, High Priority, Memory Increment and TC Interrupt Enable
  DMA1_Channel5->CNDTR = UARTCount;
  DMA1_Channel5->CMAR = (uint32_t)&(UARTReceiveBuffer);
  DMA1_Channel5->CPAR = (uint32_t)&(USART1->DR);
  DMA1_Channel5->CCR |= DMA_CCR_PL_1 |
						DMA_CCR_MINC |
						DMA_CCR_TCIE |
						DMA_CCR_EN;

  //Setting USART1: UART mode, Baud rate - 115200, No Parity bit, DMA1 Enabled, Tx Enabled, Rx Enabled, USART1 Enabled
  USART1->BRR |= (4 << USART_BRR_DIV_Mantissa_Pos) |
		  	  	 (5 << USART_BRR_DIV_Fraction_Pos);
  USART1->CR3 |= USART_CR3_DMAR;
  USART1->CR1 |= USART_CR1_UE 	  |
		  	  	 USART_CR1_TE 	  |
				 USART_CR1_RE;

  //Setting SPI1: Fsck = 4MHz, Master mode, NSS Disabled, CRC Enabled, TxDMA Enabled, RxDMA Enabled, SPI1 Enabled
  //(Error Interrupt is removed as it's done manually)
  SPI1->CR2 |= SPI_CR2_TXDMAEN |
		  	   SPI_CR2_RXDMAEN;
  SPI1->CR1 |= SPI_CR1_CRCEN |
		  	   SPI_CR1_SPE	 |
			   SPI_CR1_MSTR;

  //Enabling IRQs:
  NVIC_EnableIRQ(DMA1_Channel2_IRQn);
  NVIC_EnableIRQ(DMA1_Channel3_IRQn);
  NVIC_EnableIRQ(DMA1_Channel5_IRQn);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

  //Initial conditions for Variables
  uint8_t UARTCounter = UARTCount, UARTIndex, DMACounter;
  while (1)
  {
	  //If SPI Transmitted all the commands, and yet to send CRC7 byte
	  if (FlagRegister & CRCTransmit)
	  {
		  //(XXX WIP)
		  //while (spitx is free)
		  //transmit crc7
	  }

	  //(XXX WIP)If SPI has successfully transmitted command, wait until either receives valid response or New UART receive

	  //DMACounter is used for safety to avoid DMA updates affecting If condition until it completes
	  DMACounter = DMA1_Channel5->CNDTR;

	  //If UART received any Data at all:
	  if (UARTCounter != DMACounter)
	  {
		  UARTIndex = UARTCount - UARTCounter;
		  //If the Latest Data received, a LineFeed (which means, the end of packet):
		  if (UARTReceiveBuffer[UARTIndex] == 0x0A)
		  {
			  //Resets and USART DMA (so that, the next UART Rx will be at USARTReceiveBuffer[0])
			  DMA1_Channel5->CCR &= ~DMA_CCR_EN;
			  DMA1_Channel5->CNDTR = UARTCount;
			  DMA1_Channel5->CCR |= DMA_CCR_EN;
			  //Indication that UART Received (XXX having 'Y' for SPI Receive success WIP)
			  FlagRegister |= ValidPacket |
					  	  	  Transmity;

			  //j here will be the Counter Value for SPI1-Tx DMA
			  uint8_t j = 0, l;
			  //Loops by 3 steps (Since each Byte is expected to be in 'XX ' format):
			  for (uint8_t i = 0; i < (UARTIndex - 2); i += 3)
			  {
				  //If Each Byte packet is Hex characters, while last byte in Byte packet is ' ':
				  if (((UARTReceiveBuffer[i] >= '0' && UARTReceiveBuffer[i] <= '9') ||
					   (UARTReceiveBuffer[i] >= 'A' && UARTReceiveBuffer[i] <= 'F')) &&
					  ((UARTReceiveBuffer[i+1] >= '0' && UARTReceiveBuffer[i+1] <= '9') ||
					   (UARTReceiveBuffer[i+1] >= 'A' && UARTReceiveBuffer[i+1] <= 'F')) &&
					   (UARTReceiveBuffer[i+2] == ' ' || UARTReceiveBuffer[i+2] == '\n'))
				  {
					  //Following Code converts the Byte packets into actual Hex values:
					  SPITransmitBuffer[j] = 0;
					  if (UARTReceiveBuffer[i+1] < 'A') SPITransmitBuffer[j] = UARTReceiveBuffer[i+1] - 0x30;
					  else SPITransmitBuffer[j] = UARTReceiveBuffer[i+1] - 0x37;
					  if (UARTReceiveBuffer[i] < 'A') l = UARTReceiveBuffer[i] - 0x30;
					  else l = UARTReceiveBuffer[i] - 0x37;
					  for (uint8_t k = 0; k < l; k++) SPITransmitBuffer[j] += 0x10;
				  }
				  //If Any of the Byte packet is not of the format, Fails the entire Packet
				  else FlagRegister &= ~ValidPacket;
				  j++;
			  }

			  //If All the above Byte packets are in format:
			  if (FlagRegister & ValidPacket)
			  {
				  //Enable SPI1-Tx with the Counter value (j - 1, because last byte is for Response Byte size)
				  DMA1_Channel3->CNDTR = j - 1;
				  DMA1_Channel3->CCR |= DMA_CCR_EN;
				  //Enable SPI1-Rx with the Counter value
				  DMA1_Channel2->CNDTR = SPITransmitBuffer[j];
				  DMA1_Channel2->CCR |= DMA_CCR_EN;
				  //Setting flag for wait(XXX WIP)
				  FlagRegister |= SPIResponseWait;
			  }
			  //If the packet is not in format, waits and prints 'e'
			  else FlagRegister |= Transmite;
		  }
		  //Updates UART Counter for the next IF condition
		  UARTCounter = DMACounter;
	  }

	  //If UART Tx is free:
	  if (USART1->SR & USART_SR_TXE)
	  {
		  //If packet from UART is good:
		  if (FlagRegister & Transmity)
		  {
			  FlagRegister &= ~Transmity;
			  USART1->DR = 'y';
		  }
		  //If there is an error in SPI side (ELSE IF since all use same nested IF condition):
		  else if (FlagRegister & TransmitE)
		  {
		  	  FlagRegister &= ~TransmitE;
		  	  USART1->DR = 'E';
		  }
		  //If there is an error in UART side (Data Override):
		  else if (FlagRegister & TransmitF)
		  {
			  FlagRegister &= ~TransmitF;
			  USART1->DR = 'F';
		  }
		  //If there is an error in UART side (Invalid Format):
		  else if (FlagRegister & Transmite)
		  {
			  FlagRegister &= ~Transmite;
		  	  USART1->DR = 'e';
		  }
	  }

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
  LL_FLASH_SetLatency(LL_FLASH_LATENCY_0);
  while(LL_FLASH_GetLatency()!= LL_FLASH_LATENCY_0)
  {
  }
  LL_RCC_HSE_Enable();

   /* Wait till HSE is ready */
  while(LL_RCC_HSE_IsReady() != 1)
  {

  }
  LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
  LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_1);
  LL_RCC_SetAPB2Prescaler(LL_RCC_APB2_DIV_1);
  LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_HSE);

   /* Wait till System clock is ready */
  while(LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_HSE)
  {

  }
  LL_Init1msTick(8000000);
  LL_SetSystemCoreClock(8000000);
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
