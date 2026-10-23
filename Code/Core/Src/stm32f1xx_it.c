/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    stm32f1xx_it.c
  * @brief   Interrupt Service Routines.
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
#include "stm32f1xx_it.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN TD */

/* USER CODE END TD */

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
#define ValidPacket 		(1 << 0)
#define SPIResponseWait 	(1 << 1)
#define CRCTransmit 		(1 << 2)
#define SPIResponseReceived (1 << 3)
#define TransmitE 			(1 << 4)
#define TransmitF 			(1 << 5)
#define Transmity 			(1 << 6)
#define Transmite 			(1 << 7)
#define TransmitY			(1 << 8)
#define TransmitLF			(1 << 9)

//Flag Register
extern volatile uint16_t FlagRegister;
//Used to enter LineFeed after Response completes
//SPIReceiveBuffer is used to receive Response from the SD Card
extern uint8_t SPIReceiveBuffer[SPICount];
extern uint8_t SPITransmitCounter;
//CRC7 registers where CRC7 will be modified for SD Card's specifications
extern uint8_t TxCRC7;
extern uint8_t RxCRC7;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

//SPI1-Rx DMA's ISR:
//(This DMA needs to be in one-pulse mode)
void DMA1_Channel2_IRQHandler (void)
{
	//Disables SPI Rx's DMA
	DMA1->IFCR = DMA_IFCR_CTCIF2;
	DMA1_Channel2->CCR &= ~DMA_CCR_EN;
	//Setting flag to send response back to User
	FlagRegister |= SPIResponseReceived;
	//Enters LineFeed after the last Response byte
	SPIReceiveBuffer[SPITransmitCounter] = 0x0A;
}

//SPI1-Tx DMA's ISR:
//(This DMA needs to be in one-pulse mode)
void DMA1_Channel3_IRQHandler (void)
{
	//Clears Interrupt flag and disables DMA
	DMA1->IFCR = DMA_IFCR_CTCIF3;
	DMA1_Channel3->CCR &= ~DMA_CCR_EN;
	//(XXX untested, and doesn't have initialization stage)
	TxCRC7 = (SPI1->TXCRCR << 1) + 1;
	FlagRegister |= CRCTransmit;
}

//USART1-Tx DMA's ISR:
//(This DMA needs to be in one-pulse mode)
void DMA1_Channel4_IRQHandler (void)
{
	//Clears Interrupt flag and disables DMA
	DMA1->IFCR = DMA_IFCR_CTCIF3;
	DMA1_Channel4->CCR &= ~DMA_CCR_EN;
	//Set flag to transmit a 'Y' indicating UART Tx success
	FlagRegister |= TransmitY;
}

//UART1-Rx DMA's ISR:
//(This DMA needs to be active all the time for Data reception from the User)
//(Reaching this ISR indicates that the Data from the user is either exceeds the maximum UARTReceiveBuffer size, or User never entered LineFeed)
void DMA1_Channel5_IRQHandler(void)
{
	//Clears Interrupt flag and resets DMA with Maximum Counter value
	DMA1->IFCR = DMA_IFCR_CTCIF5;
	DMA1_Channel5->CCR &= ~DMA_CCR_EN;
	DMA1_Channel5->CNDTR = UARTCount;
	DMA1_Channel5->CCR |= DMA_CCR_EN;
	//Sets flag to Transmit a 'F' indicating error Data Override
	FlagRegister |= TransmitF;
}

/* USER CODE END 0 */

/* External variables --------------------------------------------------------*/

/* USER CODE BEGIN EV */

/* USER CODE END EV */

/******************************************************************************/
/*           Cortex-M3 Processor Interruption and Exception Handlers          */
/******************************************************************************/
/**
  * @brief This function handles Non maskable interrupt.
  */
void NMI_Handler(void)
{
  /* USER CODE BEGIN NonMaskableInt_IRQn 0 */

  /* USER CODE END NonMaskableInt_IRQn 0 */
  /* USER CODE BEGIN NonMaskableInt_IRQn 1 */
   while (1)
  {
  }
  /* USER CODE END NonMaskableInt_IRQn 1 */
}

/**
  * @brief This function handles Hard fault interrupt.
  */
void HardFault_Handler(void)
{
  /* USER CODE BEGIN HardFault_IRQn 0 */

  /* USER CODE END HardFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_HardFault_IRQn 0 */
    /* USER CODE END W1_HardFault_IRQn 0 */
  }
}

/**
  * @brief This function handles Memory management fault.
  */
void MemManage_Handler(void)
{
  /* USER CODE BEGIN MemoryManagement_IRQn 0 */

  /* USER CODE END MemoryManagement_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_MemoryManagement_IRQn 0 */
    /* USER CODE END W1_MemoryManagement_IRQn 0 */
  }
}

/**
  * @brief This function handles Prefetch fault, memory access fault.
  */
void BusFault_Handler(void)
{
  /* USER CODE BEGIN BusFault_IRQn 0 */

  /* USER CODE END BusFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_BusFault_IRQn 0 */
    /* USER CODE END W1_BusFault_IRQn 0 */
  }
}

/**
  * @brief This function handles Undefined instruction or illegal state.
  */
void UsageFault_Handler(void)
{
  /* USER CODE BEGIN UsageFault_IRQn 0 */

  /* USER CODE END UsageFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_UsageFault_IRQn 0 */
    /* USER CODE END W1_UsageFault_IRQn 0 */
  }
}

/**
  * @brief This function handles System service call via SWI instruction.
  */
void SVC_Handler(void)
{
  /* USER CODE BEGIN SVCall_IRQn 0 */

  /* USER CODE END SVCall_IRQn 0 */
  /* USER CODE BEGIN SVCall_IRQn 1 */

  /* USER CODE END SVCall_IRQn 1 */
}

/**
  * @brief This function handles Debug monitor.
  */
void DebugMon_Handler(void)
{
  /* USER CODE BEGIN DebugMonitor_IRQn 0 */

  /* USER CODE END DebugMonitor_IRQn 0 */
  /* USER CODE BEGIN DebugMonitor_IRQn 1 */

  /* USER CODE END DebugMonitor_IRQn 1 */
}

/**
  * @brief This function handles Pendable request for system service.
  */
void PendSV_Handler(void)
{
  /* USER CODE BEGIN PendSV_IRQn 0 */

  /* USER CODE END PendSV_IRQn 0 */
  /* USER CODE BEGIN PendSV_IRQn 1 */

  /* USER CODE END PendSV_IRQn 1 */
}

/**
  * @brief This function handles System tick timer.
  */
void SysTick_Handler(void)
{
  /* USER CODE BEGIN SysTick_IRQn 0 */

  /* USER CODE END SysTick_IRQn 0 */

  /* USER CODE BEGIN SysTick_IRQn 1 */

  /* USER CODE END SysTick_IRQn 1 */
}

/******************************************************************************/
/* STM32F1xx Peripheral Interrupt Handlers                                    */
/* Add here the Interrupt Handlers for the used peripherals.                  */
/* For the available peripheral interrupt handler names,                      */
/* please refer to the startup file (startup_stm32f1xx.s).                    */
/******************************************************************************/

/* USER CODE BEGIN 1 */

/* USER CODE END 1 */
