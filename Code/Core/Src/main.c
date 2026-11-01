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

//Maximum allocated byte value for UART
#define UARTCount 20

//FlagRegister's Flag Definition
#define ValidPacket 		(1 << 0)
#define SPIReceiveComplete	(1 << 1)
#define SPITransmitComplete	(1 << 2)
#define SPIReceiveError		(1 << 3)
#define SPIIdleState		(1 << 4)
#define SPIReadError		(1 << 5)
#define SPINotIdle			(1 << 6)
#define SPIWriteError		(1 << 7)

//Flag Register
volatile uint16_t FlagRegister = 0;
//UARTReceiveBuffer is used to receive Data, No. of SPI Rx bytes, and LineFeed
uint8_t UARTReceiveBuffer[UARTCount];
//UARTTransmitBuffer is used to send the Response back to User
uint8_t UARTTransmitBuffer[UARTCount];
//SPIReceiveBuffer is used to receive data bytes from the SD Card
uint8_t SPIReceiveBuffer[514];
//SPITransmitBuffer is used to Transmit SPI Commands to the SD Card
//uint8_t SPITransmitBuffer[514];
//SPIReceiveBuffer is used to receive Response from the SD Card
uint8_t SPIResponseBuffer[6];

uint8_t SPIInit[48] = {0x40, 0x00, 0x00, 0x00, 0x00, 0x95, //[0] - CMD0
					   0x48, 0x00, 0x00, 0x01, 0xA5, 0x69, //[1] - CMD8
					   0x77, 0x00, 0x00, 0x00, 0x00, 0x65, //[2] - CMD55
					   0x69, 0x40, 0x00, 0x00, 0x00, 0x77, //[3] - ACMD41
					   0x7A, 0x00, 0x00, 0x00, 0x00, 0xFD, //[4] - CMD58
					   0X51, 0x00, 0x00, 0x00, 0x00, 0xFF, //[5] - CMD17
					   0x58, 0x00, 0x00, 0x00, 0x00, 0xFF, //[6] - CMD24
					   0x4D, 0x00, 0x00, 0x00, 0x00, 0xFF};//[7] - CMD13

//Dummy byte used for SPIReadBlock
const uint8_t DummyByte = 0xFF;

//Test values for SPIWriteBlock:
uint8_t SPITransmitBuffer[512] = {
		0x12,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,
		0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,
		0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,
		0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,
		0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,
		0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,
		0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,
		0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,
		0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,
		0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,
		0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,
		0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,
		0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,
		0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,
		0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,
		0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0x21
};

//SPITransmit is used to send Command data from SPIInit, indexed by the argument Index
void SPITransmit (uint8_t Index)
{
	//Changing Index argument into actual index corresponding the start of command
	Index *= 6;
	//Sending the 6 bytes of command with CS LOW:
	GPIOA->BSRR = GPIO_BSRR_BR15;
	for (uint8_t i = Index; i < (Index + 6); i++)
	{
		while (!(SPI1->SR & SPI_SR_TXE));
		SPI1->DR = SPIInit[i];
	}

}

//SPIReceive is used to receive Response from SD Card, with no of bytes given by the argument Bytes
void SPIReceive (uint8_t Bytes)
{
	uint8_t ByteCounter = 0;
	//ByteCounter increments each time the received bytes is actual response, and breaks the loop when ByteCounter = Bytes
	while (ByteCounter != Bytes)
	{
		while (!(SPI1->SR & SPI_SR_TXE));
		SPI1->DR = 0xFF;
		while (!(SPI1->SR & SPI_SR_RXNE));
		uint8_t SPIBuffer = SPI1->DR;
		if ((SPIBuffer != 0xFF) || (FlagRegister & ValidPacket))
		{
			FlagRegister |= ValidPacket;
			SPIResponseBuffer[ByteCounter] = SPIBuffer;
			ByteCounter++;
		}
	}

	//Once all the response bytes are stored in SPIResponseBuffer: clearing the used flags
	FlagRegister &= ~ValidPacket;
	//Sending a 0xFF with CS HIGH for clock synchronization
	GPIOA->BSRR = GPIO_BSRR_BS15;
	while (!(SPI1->SR & SPI_SR_TXE));
	SPI1->DR = 0xFF;
}

//SPIReadBlock is used to store data from the SD Card to SPIReceiveBuffer, with SD Card's Sector is selected by the argument Sector
void SPIReadBlock (uint32_t Sector)
{
	//Clearing the flags used in this function, and setting the address bytes in the CMD17 argument
	FlagRegister &= ~(SPIIdleState | SPIReadError);
	uint8_t SPIReadBuffer = 0xFF;
	for (uint8_t i = 0; i < 4; i++) SPIInit[34 - i] = (uint8_t) ((Sector >> (i  * 8)) & 0xFF);
	//Transmitting CMD17 (Read Single Block)
	SPITransmit(5);

	//Loops until SD Card sends a Start token, while handling R1 response:
	while (SPIReadBuffer != 0xFE)
	{
		while (!(SPI1->SR & SPI_SR_TXE));
		SPI1->DR = 0xFF;
		while (!(SPI1->SR & SPI_SR_RXNE));
		SPIReadBuffer = SPI1->DR;

		//Checks for Data Error token, and only checks when R1 response is received and is not in Idle State: Sets SPIReadError and exits function
		if ((FlagRegister & SPINotIdle) && (SPIReadBuffer <= 0x0F))
		{
			FlagRegister &= ~SPINotIdle;
			FlagRegister |= SPIReadError;
			goto SPIReadBlockEND;
		}

		//Checks if R1 response is received and is in Idle State: Sets SPIIdleState flag and exits function
		else if (SPIReadBuffer == 0x01)
		{
			FlagRegister |= SPIIdleState;
			goto SPIReadBlockEND;
		}
		//Checks if R1 response is received and is not in Idle State: Sets SPINotIdle flag for the first IF condition
		else if (SPIReadBuffer == 0x00) FlagRegister |= SPINotIdle;
	}

	//When SD Card send a Start token: Set both DMAs of SPI:
	//SPI1-Rx's DMA is set to receive 512 bytes and store them to SPIReceiveBuffer
	DMA1_Channel2->CNDTR = 512;
	DMA1_Channel2->CCR |= DMA_CCR_EN;
	//SPI1-Tx's DMA is set to transmit 0xFF to SPI1 DR, 512 times (for SPI to send clock pulses)
	DMA1_Channel3->CNDTR = 512;
	DMA1_Channel3->CMAR = (uint32_t) & (DummyByte);
	DMA1_Channel3->CCR = DMA_CCR_PL_1 |
						 DMA_CCR_DIR  |
						 DMA_CCR_TCIE |
						 DMA_CCR_EN;
	//Wait until all the data is sent and received by the DMA
	while (!(FlagRegister & SPIReceiveComplete));

	//Receive 2 more bytes from the SD Card as CRC16 (discarded)
	SPIReceive(2);

	//Clearing both DMA flags used in this function
	FlagRegister &= ~(SPIReceiveComplete | SPITransmitComplete);

	SPIReadBlockEND:;
}

//SPIReadBlock is used to write data from SPITransmitBuffer to the SD Card, with SD Card's Sector is selected by the argument Sector
void SPIWriteBlock (uint32_t Sector)
{
	//Clearing the flags used in this function, and setting the address bytes in the CMD24 argument
	FlagRegister &= ~(SPIIdleState | SPIWriteError);
	uint8_t SPIWriteBuffer = 0xFF;
	for (uint8_t i = 0; i < 4; i++) SPIInit[40 - i] = (uint8_t) ((Sector >> (i * 8)) & 0xFF);
	//Transmitting CMD24 (Write Single Block):
	SPITransmit(6);

	//Performs SPIReceive function, without sending synchronization sequence
	while (SPIWriteBuffer != 0x00)
	{
		while (!(SPI1->SR & SPI_SR_TXE));
		SPI1->DR = 0xFF;
		while (!(SPI1->SR & SPI_SR_RXNE));
		SPIWriteBuffer = SPI1->DR;
		if (SPIWriteBuffer == 0x01)
		{
			FlagRegister |= SPIIdleState;
			goto SPIWriteBlockEND;
		}
	}

	//Sending 1 more dummy byte for delay to the SD Card driver:
	while (!(SPI1->SR & SPI_SR_TXE));
	SPI1->DR = 0xFF;
	//Sending a Start token to the card:
	while (!(SPI1->SR & SPI_SR_TXE));
	SPI1->DR = 0xFE;

	//SPI1-Tx's DMA is set to transmit bytes from SPITransmitBuffer to SPI1 DR, 512 times
	DMA1_Channel3->CNDTR = 512;
	DMA1_Channel3->CMAR = (uint32_t) & (SPITransmitBuffer);
	DMA1_Channel3->CCR = DMA_CCR_PL_1 |
						 DMA_CCR_PL_0 |
						 DMA_CCR_MINC |
						 DMA_CCR_DIR  |
						 DMA_CCR_TCIE |
						 DMA_CCR_EN;
	//Wait until all the bytes are sent by the DMA
	while (!(FlagRegister & SPITransmitComplete));
	//Clearing flags used by DMA
	FlagRegister &= ~SPITransmitComplete;

	//Loops until a Data Response token with Data Accepted bit is received:
	while (SPIWriteBuffer != 0x05)
	{
		while (!(SPI1->SR & SPI_SR_TXE));
		SPI1->DR = 0xFF;
		while (!(SPI1->SR & SPI_SR_RXNE));
		SPIWriteBuffer = (SPI1->DR & 0x1F);
		//If the Data Response token returns error: Set SPIWriteError flag and exit function
		if ((SPIWriteBuffer < 0x10) && (SPIWriteBuffer != 0x05))
		{
			FlagRegister |= SPIWriteError;
			goto SPIWriteBlockEND;
		}
	}

	//Loops until 0xFF is being sent by the card (card sends 00 until data is written):
	while (SPIWriteBuffer != 0xFF)
	{
		while (!(SPI1->SR & SPI_SR_TXE));
		SPI1->DR = 0xFF;
		while (!(SPI1->SR & SPI_SR_RXNE));
		SPIWriteBuffer = SPI1->DR;
	}

	//Transmitting CMD13 (Check Status) and receiving an R2 response:
	SPITransmit(7);
	SPIReceive(2);
	//If the 16 bit response is not clear (has some error): Set SPIWriteError flag and exit loop:
	if ((SPIResponseBuffer[0] != 0x00) ||
		(SPIResponseBuffer[1] != 0x00))	FlagRegister |= SPIWriteError;

	SPIWriteBlockEND:;
}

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

  //Enabling Clock for DMA1, USART1, SPI1, GPIOB, GPIOA and AFIO
  RCC->AHBENR |= RCC_AHBENR_DMA1EN;
  RCC->APB2ENR |= //RCC_APB2ENR_USART1EN |
		  	  	  RCC_APB2ENR_SPI1EN   |
				  RCC_APB2ENR_IOPBEN   |
		  	  	  RCC_APB2ENR_IOPAEN   |
		  	  	  RCC_APB2ENR_AFIOEN;

  //Setting GPIOA pins as:	B3 (SCK) 	- AF O/P (Push-Pull)
  //						B4 (MISO) 	- I/P 	 (Floating)
  //						B5 (MOSI) 	- AF O/P (Push-Pull)
  //						A15 (CS)	- GP O/P (Push-Pull)
  //						A9 (TX) 	- AF O/P (Push-Pull)
  //						A10 (RX) 	- I/P 	 (Floating)
  GPIOA->CRH &= ~(GPIO_CRH_CNF9_Msk | GPIO_CRH_CNF15_Msk);
  GPIOA->CRH |=  (GPIO_CRH_CNF9_1 | GPIO_CRH_MODE9_0 | GPIO_CRH_MODE15_0);
  GPIOB->CRL &= ~(GPIO_CRL_CNF2_Msk |GPIO_CRL_CNF3_Msk | GPIO_CRL_CNF5_Msk);
  GPIOB->CRL |=  (GPIO_CRL_MODE2_0 |GPIO_CRL_CNF3_1 | GPIO_CRL_MODE3_0 | GPIO_CRL_CNF5_1 | GPIO_CRL_MODE5_0);
  //Remapping SPI1's pins
  AFIO->MAPR |= AFIO_MAPR_SPI1_REMAP;

  //Setting DMA1 for SPI1-Rx: Memory Address - SPIReceiveBuffer, Very High Priority, Memory Increment, Peripheral - Memory and TC Interrupt Enable
  //(Counter value will be determined by the last value in UARTReceiveBuffer)
  DMA1_Channel2->CMAR = (uint32_t) & (SPIReceiveBuffer);
  DMA1_Channel2->CPAR = (uint32_t) & (SPI1->DR);
  DMA1_Channel2->CCR |= DMA_CCR_PL_1 |
		  	  	  	    DMA_CCR_PL_0 |
						DMA_CCR_MINC |
						DMA_CCR_TCIE;

  //Setting DMA1 for SPI1-Tx: Only Peripheral Address is constant (since SPI1-Tx DMA is being used by both SPIReadBlock and SPIWriteBlock)
  DMA1_Channel3->CPAR = (uint32_t) & (SPI1->DR);

  //Setting SPI1: Fsck = 250KHz, Master mode, NSS ignored & disabled, CRC Enabled, TxDMA Enabled, RxDMA Enabled, SPI1 Enabled
  SPI1->CR2 |= SPI_CR2_TXDMAEN |
		  	   SPI_CR2_RXDMAEN;
  SPI1->CR1 |= SPI_CR1_SSM  |
		  	   SPI_CR1_SSI  |
			   SPI_CR1_SPE  |
		  	   SPI_CR1_BR_2 |
			   SPI_CR1_MSTR;

  //Enabling IRQs:
  NVIC_EnableIRQ(DMA1_Channel2_IRQn);
  NVIC_EnableIRQ(DMA1_Channel3_IRQn);

  //SD Card synchronization handler:
  //Sends 10 dummy bytes to the SD Card, while CS is HIGH:
  GPIOA->BSRR = GPIO_BSRR_BS15;
  for (uint8_t i = 0; i < 10; i++)
  {
	  while (!(SPI1->SR & SPI_SR_TXE));
	  SPI1->DR = 0xFF;
  }

  CMD0:
  //Sends 10 dummy bytes to the SD Card, while CS is LOW: prevents any unfinished response reads after MCU reset (except SPIReadBlock)
  GPIOA->BSRR = GPIO_BSRR_BR15;
  for (uint8_t i = 0; i < 10; i++)
  {
	  while (!(SPI1->SR & SPI_SR_TXE));
	  SPI1->DR = 0xFF;
  }

  //Transmitting CMD0 (Idle State) and receiving an R1 response:
  SPITransmit(0);
  SPIReceive(1);
  //if SD Card returns to Idle State: Proceed, else perform CMD0 sequence again
  if (SPIResponseBuffer[0] != 0x01) goto CMD0;

  //Transmitting CMD8 (2.7-3.3V range; A5 echo) and receiving an R7 response:
  SPITransmit(1);
  SPIReceive(5);
  //if SD Card remains in Idle State; accepts voltage range; and echos back: Proceed, else perform CMD0 sequence again
  if ((SPIResponseBuffer[0] != 0x01) ||
	  (SPIResponseBuffer[3] != 0x01) ||
	  (SPIResponseBuffer[4] != 0xA5)) goto CMD0;

  ACMD41:
  //Transmitting CMD55 (Application Command) and receiving an R1 response:
  SPITransmit(2);
  SPIReceive(1);
  //If SD Card only remains in Idle State or leaves: Proceed, else perform CMD0 sequence again
  if (SPIResponseBuffer[0] > 0x01) goto CMD0;

  //Transmitting ACMD41 (Host Capacity Support) and receiving an R1 response:
  SPITransmit(3);
  SPIReceive(1);
  //If SD Card leaves Idle State: Proceed, else perform ACMD41 sequence again
  if ((SPIResponseBuffer[0] != 0x00)) goto ACMD41;

  //Transmitting CMD58 (Read OCR) and receiving an R3 response:
  SPITransmit(4);
  SPIReceive(5);
  //If SD Card is Initialized and is High Capacity: Proceed, else perform CMD0 sequence again
  if ((SPIResponseBuffer[0] != 0x00) ||
	 (!(SPIResponseBuffer[1] & (1 << 6)))) goto CMD0;

  //DataTransferMode: Switching SPI's Fsck to 4MHz
  SPI1->CR1 &= ~SPI_CR1_BR_2;

  //Performing a SPIReadBlock function:
  CMD17:
  SPIReadBlock(1);
  //If SPIReadBlock found the SD Card in Idle State: Perform CMD0 sequence again
  if (FlagRegister & SPIIdleState) goto CMD0;
  //If SPIReadBlock received a Data Error token: Perform CMD17 sequence again
  if (FlagRegister & SPIReadError) goto CMD17;

  //Performing a SPIWriteBlock function:
  CMD24:
  SPIWriteBlock(1);
  //If SPIWriteBlock found the SD Card in Idle State: Perform CMD0 sequence again
  if (FlagRegister & SPIIdleState) goto CMD0;
  //If SPIWriteBlock received a bad Data Response token, or bad Response from CMD13: Perform CMD24 sequence again
  if (FlagRegister & SPIWriteError) goto CMD24;

  //Indication through LED, that the SPI Read and Write functions were performed successfully
  GPIOB->BSRR = GPIO_BSRR_BS2;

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
