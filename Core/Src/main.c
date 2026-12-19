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
#include <stdio.h>
#include <string.h>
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
UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */
// For Keypad 4x4
GPIO_TypeDef* rowPorts[4] = {GPIOB,GPIOB,GPIOB,GPIOB};
uint16_t rowPins[4] = {GPIO_PIN_3,GPIO_PIN_4,GPIO_PIN_5,GPIO_PIN_6};

GPIO_TypeDef* colPorts[4] = {GPIOB,GPIOB,GPIOB,GPIOB};
uint16_t colPins[4] = {GPIO_PIN_12,GPIO_PIN_13,GPIO_PIN_14,GPIO_PIN_15};

//For 4 Digit 7 Segment Display
GPIO_TypeDef* segPorts[8] = {GPIOA,GPIOA,GPIOA,GPIOA,GPIOA,GPIOA,GPIOA,GPIOA};
uint16_t segPins[8] = {GPIO_PIN_0,GPIO_PIN_1,GPIO_PIN_2,GPIO_PIN_3,GPIO_PIN_4,GPIO_PIN_5,GPIO_PIN_6,GPIO_PIN_7};

GPIO_TypeDef* digitPorts[4] = {GPIOB,GPIOB,GPIOB,GPIOB};
uint16_t digitPins[4] = {GPIO_PIN_0,GPIO_PIN_1,GPIO_PIN_10,GPIO_PIN_11};

uint8_t Digits[4]; //left most 3,2,1,0 right most

// Keypad scan index (0..15) in row/column order:
//Row 0: 1,  	2, 	 3,		A(+)
//Row 1: 4,  	5, 	 6,		B(-)
//Row 2: 7,  	8, 	 9, 	C(*/x)
//Row 3:*/Clear,0, 	 #(=),	D(/), 	null

//uint8_t Hex_Val[]={
//		0x06, 0x5B, 0x4F, 0x46,
//		0x66, 0x6D, 0x7D, 0x40,
//		0x07, 0x7F, 0x6F, 0x76,
//		0x39, 0x3F, 0x48, 0x52, 0x00};
					//	  0 	1	   2	3	  4		 5	   6	 7	   8	 9	 10/blank
uint8_t Digit_Hex[11] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F, 0x00};

#define BLANK_DIGIT 0x00
#define SEG_PLUS 	0x46
#define SEG_MINUS 	0x40
#define SEG_MUL 	0x76
#define SEG_DIV 	0x52
#define SEG_EQ 		0x48
#define SEG_D 		0x5E // d = Display
#define SEG_L 		0x38 // L = Limit
#define SEG_C 		0x39 // C = Crossed
#define SEG_U 		0x3E // U = Un for Undefined

// Calculation Part
#define OP_ADD (-1) // OP=Operator
#define OP_SUB (-2)
#define OP_MUL (-3)
#define OP_DIV (-4)
#define EQ_KEY (-5) // Equation key
#define CLR_KEY (-6) //Clear key

int8_t Cal_Val[16]={ // For calculation
		1, 		 2, 	3, 		OP_ADD,
		4, 		 5, 	6, 		OP_SUB,
		7, 		 8, 	9, 		OP_MUL,
		CLR_KEY, 0, 	EQ_KEY, OP_DIV};

uint8_t Disp_Number[4] = {BLANK_DIGIT, BLANK_DIGIT, BLANK_DIGIT, BLANK_DIGIT}; // Array full of blank digit initially, from 0-3rd position

// Calculation Variables
uint16_t First_Part_Number = 0;
uint16_t Current_Number = 0;
uint8_t Digit_Count = 0;
int8_t Active_Operator = 0;
uint8_t Second_Part = 0;
uint8_t Is_Undefined = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART1_UART_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

uint8_t Scan_Keypad(void){
	for(int col=0; col<4; col++){
		//Setting current column low
		HAL_GPIO_WritePin(colPorts[col], colPins[col], GPIO_PIN_RESET);

		// Checking each row
		for(int row=0; row<4; row++){
			if(HAL_GPIO_ReadPin(rowPorts[row], rowPins[row])==GPIO_PIN_RESET){
				HAL_Delay(50); // For Debouncing
				if(HAL_GPIO_ReadPin(rowPorts[row], rowPins[row])==GPIO_PIN_RESET){
					//Resetting column after button high
					HAL_GPIO_WritePin(colPorts[col], colPins[col], GPIO_PIN_SET);
					return (col+row*4); //Returning pressed button position
				}
			}
		}
		//Resetting column high if no button press
		HAL_GPIO_WritePin(colPorts[col], colPins[col], GPIO_PIN_SET);
	}
	return 'F'; // No key pressed
}

// Input Handling and Displaying
void Set_All_Blank(void){//Setting all blank
	for(int i=0; i<4; i++){
		Disp_Number[i] = BLANK_DIGIT;
	}
}

void Show_Symbol_Right(uint8_t Sym){
	for(int i=0; i<3; i++){
		Disp_Number[i] = BLANK_DIGIT;
	}
	Disp_Number[3] = Sym;//Only showing the Symbol on the right
}

void Show_DLC(void){
	Disp_Number[0] = SEG_D; // Digit
	Disp_Number[1] = SEG_L; // Limit
	Disp_Number[2] = SEG_C; // Crossed
	Disp_Number[3] = BLANK_DIGIT;
}

//Displaying in 4-7 Segment Displays
void Number_Display(int16_t number_to_display){

	if(number_to_display > 9999){
		Show_DLC(); // Number bigger than 4 digit, will show display limit crossed
		return;
	}

	Disp_Number[0] = (number_to_display >= 1000) ? Digit_Hex[(number_to_display/1000) % 10] : BLANK_DIGIT; // For left most digit
	Disp_Number[1] = (number_to_display >= 100) ? Digit_Hex[(number_to_display/100) % 10] : BLANK_DIGIT;
	Disp_Number[2] = (number_to_display >= 10) ? Digit_Hex[(number_to_display/10) % 10] : BLANK_DIGIT;
	Disp_Number[3] = Digit_Hex[number_to_display % 10]; // For the last array index, it will just keep the remainder hex value
}

void Refresh_7Seg_Multiplex(void){

	for(int d=0; d<4; d++){
		//Turning all digit pins low initially | Our module states that Digit on = VCC && Segment on = VCC, so after setting the digit pin we will get output, if reset no output
		for(int i=0; i<4; i++){
			HAL_GPIO_WritePin(digitPorts[i], digitPins[i], GPIO_PIN_RESET);
		}

		uint8_t The_Binary_Val = Disp_Number[d]; // the d position value of Disp_Number is the hex value we kept earlier, and hex is just a compact way to write the same 8 bit binary stored in memory
		for(int masking_bit=0; masking_bit<8; masking_bit++){
			if((The_Binary_Val & (1 << masking_bit)) != 0){ // This is bit masking, ex: when masking_bit=0, it creates a mask with a 1 and with bitwise AND
				//it isolates the 0th position of the binary value and checks, with the loop it checks all values from 0-7th position of the binary value
				HAL_GPIO_WritePin(segPorts[masking_bit], segPins[masking_bit], GPIO_PIN_SET);
				//if the bit is 1, then turn on the corresponding segment
			} else {
				HAL_GPIO_WritePin(segPorts[masking_bit], segPins[masking_bit], GPIO_PIN_RESET);
				// if the bit is 0, then turn off the corresponding segment
			}
		}

		HAL_GPIO_WritePin(digitPorts[d], digitPins[d], GPIO_PIN_SET); // Turning on each digit pins for 2ms and it will turn on that specific digit display for 2ms
		HAL_Delay(2); // Waiting 2 ms for the next refresh
	}
}

//Calculation
void Calculation(uint8_t Pressed_Position){
	int16_t Value = Cal_Val[Pressed_Position];

	if(Value==CLR_KEY){ // Clearing if pressed clear/AC
		First_Part_Number = 0;
		Current_Number = 0;
		Digit_Count = 0;
		Active_Operator = 0;
		Second_Part = 0;
		Is_Undefined = 0;
		Set_All_Blank();
		return;
	}

	//Preparing the full number and showing on display
	if(Value >= 0 && Value <= 9){
		if(Digit_Count<4){ // Ignoring extra digits if digit count is 4, keeping only the first 4 typed digits
			Current_Number = (uint16_t)(Current_Number * 10 + (uint16_t)Value);
			Digit_Count++;
			Number_Display(Current_Number); //Showing the updated number
		}
		return;
	}

	//Saving first part number and showing the operator on display
	if(Value==OP_ADD || Value== OP_SUB || Value == OP_MUL || Value==OP_DIV){
		First_Part_Number = Current_Number;
		Current_Number = 0;
		Digit_Count = 0;
		Active_Operator = Value;
		Second_Part = 1;

		if(Value==OP_ADD) Show_Symbol_Right(SEG_PLUS);
		else if(Value==OP_SUB) Show_Symbol_Right(SEG_MINUS);
		else if(Value==OP_MUL) Show_Symbol_Right(SEG_MUL);
		else Show_Symbol_Right(SEG_DIV);
		return;
	}

	//Final calculation
	 if(Value==EQ_KEY && Second_Part){
		 int32_t Result = 0;
		 Is_Undefined = 0;

		 if(Active_Operator==OP_ADD) Result = First_Part_Number + Current_Number;
		 else if(Active_Operator==OP_SUB) Result = First_Part_Number - Current_Number;
		 else if(Active_Operator==OP_MUL) Result = (int32_t) First_Part_Number * (int32_t) Current_Number;//uint16_t*uint16_t, can still stay 16 bit or can confuse compiles, where int32_t*int32_t forces a 32 bit multiplication and no wrapping
		 else if(Active_Operator==OP_DIV){
			if(Current_Number!=0) Result = First_Part_Number / Current_Number;
			else Is_Undefined = 1;
		 }

		 if(Is_Undefined){
			 Current_Number=0;
			 First_Part_Number = 0;
			 Show_Symbol_Right(SEG_U);//Showing Undefined
		 }else if(Result>9999) {
			 Show_DLC(); //Showing display limit crossed
			 First_Part_Number =0;
			 Current_Number=0;
		 }else if(Result<0){
			 Current_Number=0;
			 First_Part_Number = 0;
			 Number_Display(Current_Number); // Showing number below zero is increasing code complexity, yet certainly do-able, but we are avoiding now
		 }else{
			 Current_Number= Result;
			 First_Part_Number =Result; // So it can be immediately used for next calculation
			 Number_Display(Current_Number);
		 }

		 //Resetting variables for next calculation
		 Digit_Count=0;
		 Active_Operator=0;
		 Second_Part=0;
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
	uint8_t MSG[50]={'\0'};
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
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  static uint8_t Previous_Key = 'F'; //Static, so this variable does not get reset on while loop iterations, & remebers last pressed digit
	  uint8_t key = Scan_Keypad();
	  if(key !='F' && key != Previous_Key){ //If pressed, it will be "key==Previous_Key", Calculation() will not be called, and same number will not be displayed multiple time in a single press
		  Calculation(key); // Sending the current pressed position for calculation
		  sprintf((char *)MSG, "Pressed Button Position: %d\r\n", key);
		  HAL_UART_Transmit(&huart1, (uint8_t*)MSG, sizeof(MSG), 100);
	  }

	  Previous_Key=key; //When released, Scan_Keypad() returns 'F', then on the next press if same number is pressed, it will show that number, since it fulfills "if" block requirement
	  Refresh_7Seg_Multiplex(); // It keeps refreshing the display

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

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 9600;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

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
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3
                          |GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_7, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_10|GPIO_PIN_11
                          |GPIO_PIN_12|GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15, GPIO_PIN_RESET);

  /*Configure GPIO pins : PA0 PA1 PA2 PA3
                           PA4 PA5 PA6 PA7 */
  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3
                          |GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_7;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : PB0 PB1 PB10 PB11
                           PB12 PB13 PB14 PB15 */
  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_10|GPIO_PIN_11
                          |GPIO_PIN_12|GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : PB3 PB4 PB5 PB6 */
  GPIO_InitStruct.Pin = GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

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
