/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include <stdbool.h>
#include <stdio.h>
#include <time.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
// 1602 I2C address
#define I2C_ADDR 0x27 // I2C address of the PCF8574

// 1602 dimensions
#define LCD_ROWS 2 // Number of rows on the LCD
#define LCD_COLS 16 // Number of columns on the LCD

// 1602 message bit numbers
#define DC_BIT 0 // Data/Command bit (register select bit)
#define EN_BIT 2 // Enable bit
#define BL_BIT 3 // Backlight bit
#define D4_BIT 4 // Data 4 bit
#define D5_BIT 5 // Data 5 bit
#define D6_BIT 6 // Data 6 bit
#define D7_BIT 7 // Data 7 bit
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

I2C_HandleTypeDef hi2c1;

TIM_HandleTypeDef htim2;
TIM_HandleTypeDef htim16;

/* USER CODE BEGIN PV */
bool enter = false;
bool button_pressed = false;
bool show_timer = false;
bool collecting = false;
bool timer_end = false;
int binary_number;
int last_key;
int binary_array[10];
int timer_count = 0;
int timer = 11;
int random_upper = 7;
int random_lower = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_ADC1_Init(void);
static void MX_TIM2_Init(void);
static void MX_TIM16_Init(void);
/* USER CODE BEGIN PFP */
void CharLCD_Write_Nibble (uint8_t nibble, uint8_t dc);
void CharLCD_Send_Cmd(uint8_t cmd);
void CharLCD_Send_Data(uint8_t data);
void CharLCD_Init();
void CharLCD_Write_String(char *str);
void CharLCD_Set_Cursor(uint8_t row, uint8_t column);
void CharLCD_Clear(void);
void PrintToLCD1602(void);
int get_binary_numbers ();
int get_user_answer(int user_answer);
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin);
uint8_t keypad_decode();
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
	srand(time(NULL)); // random seed based on time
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
  MX_I2C1_Init();
  MX_ADC1_Init();
  MX_TIM2_Init();
  MX_TIM16_Init();
  /* USER CODE BEGIN 2 */
  CharLCD_Init(); // Initialize the LCD
  HAL_TIM_Base_Start_IT(&htim16); // Start Timer 16
  // Begin displaying the program/Welcome screen
  CharLCD_Write_String("Welcome to the");
  CharLCD_Set_Cursor(1, 0);
  CharLCD_Write_String("Binary Teacher!");
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
	while (1)
	{
		if (last_key == 15) { // go to the second 'page'/list options
			CharLCD_Set_Cursor(0, 0);
			CharLCD_Write_String("Pick one       ");
			CharLCD_Set_Cursor(1, 0);
			CharLCD_Write_String("A: D2B  B: Math ");

			if (button_pressed) {
				button_pressed = false; // clear flag

				switch (last_key) {	// last_key is a call to the keypad_decode function
					case 10:		// convert decimal to binary
						enter = true;
						CharLCD_Clear();
						while (enter) {
							if (last_key <= 8) {	// numbers 0-8. 9 is not accepted in this part
								PrintToLCD1602();	// any entered decimal number is displayed along with binary equivalent
							}
							else if (last_key == 15) {	// end binary conversion option
								enter = false;
								CharLCD_Clear();
								// CharLCD_Write_String("Test"); /* for debugging */
								 break;
							}
						}
						break;	// end case 10

					case 11:	// binary addition math problems
						CharLCD_Clear();
						int correct_answer = get_binary_numbers();	// put the generated answer into a variable
						get_user_answer(correct_answer);			// compare user answer to generated answer
						timer_count = 0;							// used for the countdown display
						timer = 11;
						if (last_key == 15) {						// exit section
							CharLCD_Clear();
							break;
						}
						break;	// exit case 11

					default: // if a button is clicked that isn't connected to an option
						  if (last_key != 15 || last_key != 11 || last_key != 14 || last_key != 10) {
							  CharLCD_Set_Cursor(0, 0);
							  CharLCD_Write_String("Pick a valid    ");
							  CharLCD_Set_Cursor(1, 0);
							  CharLCD_Write_String("option.         ");
						  } else { break; }
						break;
				  }
			  }
		/* USER CODE END WHILE */

		/* USER CODE BEGIN 3 */
	  }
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

  /** Configure the main internal regulator output voltage */
  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure. */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 10;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV7;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_MultiModeTypeDef multimode = {0};
  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Common config */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV1;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc1.Init.LowPowerAutoWait = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  hadc1.Init.OversamplingMode = DISABLE;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure the ADC multi-mode */
  multimode.Mode = ADC_MODE_INDEPENDENT;
  if (HAL_ADCEx_MultiModeConfigChannel(&hadc1, &multimode) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel */
  sConfig.Channel = ADC_CHANNEL_2;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_2CYCLES_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.Timing = 0x10D19CE4;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 0;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 79999;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */

}

/**
  * @brief TIM16 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM16_Init(void)
{

  /* USER CODE BEGIN TIM16_Init 0 */

  /* USER CODE END TIM16_Init 0 */

  /* USER CODE BEGIN TIM16_Init 1 */

  /* USER CODE END TIM16_Init 1 */
  htim16.Instance = TIM16;
  htim16.Init.Prescaler = 7999;
  htim16.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim16.Init.Period = 9999;
  htim16.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim16.Init.RepetitionCounter = 0;
  htim16.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim16) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM16_Init 2 */

  /* USER CODE END TIM16_Init 2 */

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
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, LD2_Pin|Y_LED_Pin|G_LED_Pin|B_LED_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(R_LED_GPIO_Port, R_LED_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : RESTART_PROGRAM_Pin */
  GPIO_InitStruct.Pin = RESTART_PROGRAM_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(RESTART_PROGRAM_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : DATA_AVAILABLE_Pin */
  GPIO_InitStruct.Pin = DATA_AVAILABLE_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(DATA_AVAILABLE_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : DATA0_Pin DATA1_Pin DATA2_Pin */
  GPIO_InitStruct.Pin = DATA0_Pin|DATA1_Pin|DATA2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : LD2_Pin Y_LED_Pin G_LED_Pin B_LED_Pin */
  GPIO_InitStruct.Pin = LD2_Pin|Y_LED_Pin|G_LED_Pin|B_LED_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : R_LED_Pin */
  GPIO_InitStruct.Pin = R_LED_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(R_LED_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : DATA3_Pin */
  GPIO_InitStruct.Pin = DATA3_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(DATA3_GPIO_Port, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI0_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(EXTI0_IRQn);

  HAL_NVIC_SetPriority(EXTI15_10_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

// Callback: this ISR triggers when any timer has rolled over
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	char cast_tim_to_str[6];
	// Check which timer triggered this callback
	if (htim == &htim16) // if the timer triggered was Timer16
	{
		HAL_GPIO_TogglePin(R_LED_GPIO_Port, R_LED_Pin); // toggle LED. for debugging

		if (show_timer == true) {	// set in get_user_answer
			timer_count++; // increment this every second
			timer--; // decrement this every second
			CharLCD_Set_Cursor(1, 14); // put in bottom right corner of the screen

			if (timer_count < 12) { // allows for all numbers 10-0 to print
				// until the comparison is reached each second does the following
				sprintf(cast_tim_to_str, "%d", timer); // format the number
				CharLCD_Write_String("  "); // clears the'0' from '10' so it displays the rest of the countdown correctly
				CharLCD_Set_Cursor(1, 14); // put in bottom right corner of the screen
				CharLCD_Write_String(cast_tim_to_str); // print the countdown to the screen
			}

			if (timer == 0) {	// runs if user does not enter a number in time
				timer_end = true;
				CharLCD_Clear();
				CharLCD_Set_Cursor(0, 3);
				CharLCD_Write_String("Time's up!");
				CharLCD_Set_Cursor(1, 3);
				CharLCD_Write_String("Try again!");
				return;
			}
		}
	}
}

// This function reads the four data pins from the keypad encoder and maps them to the key value
/**
 * @brief Write a 4-bit nibble to the LCD via I2C
 * @param nibble: 4-bit data to send (lower 4 bits)
 * @param dc: data/command (1 = data, 0 = command)
 * @retval None
 */
void CharLCD_Write_Nibble(uint8_t nibble, uint8_t dc) {
 uint8_t data = nibble << D4_BIT; // Shift nibble to D4-D7 position
 data |= dc << DC_BIT; // Set DC bit for data/command selection
 data |= 1 << BL_BIT; // Include backlight state in data
 data |= 1 << EN_BIT; // Set enable bit high
 HAL_I2C_Master_Transmit(&hi2c1, I2C_ADDR << 1, &data, 1, 100); // Send data with EN high
 HAL_Delay(1); // Wait for data setup
 data &= ~(1 << EN_BIT); // Clear enable bit (falling edge triggers LCD)
 HAL_I2C_Master_Transmit(&hi2c1, I2C_ADDR << 1, &data, 1, 100); // Send data with EN low
}

/*
 * @brief Send command to LCD
 * @param cmd: 8-bit command to send to LCD controller
 * @retval None
 */
void CharLCD_Send_Cmd(uint8_t cmd) {
 uint8_t upper_nibble = cmd >> 4; // Extract upper 4 bits
 uint8_t lower_nibble = cmd & 0x0F; // Extract lower 4 bits
 CharLCD_Write_Nibble(upper_nibble, 0); // Send upper nibble (DC=0 for command)
 CharLCD_Write_Nibble(lower_nibble, 0); // Send lower nibble (DC=0 for command)
 if (cmd == 0x01 || cmd == 0x02) { // Clear display or return home commands
 HAL_Delay(2); // These commands need extra time
 }
}

/**
 * @brief Send data (character) to LCD
 * @param data: 8-bit character data to display
 * @retval None
 */
void CharLCD_Send_Data(uint8_t data) {
 uint8_t upper_nibble = data >> 4; // Extract upper 4 bits
 uint8_t lower_nibble = data & 0x0F; // Extract lower 4 bits
 CharLCD_Write_Nibble(upper_nibble, 1); // Send upper nibble (DC=1 for data)
 CharLCD_Write_Nibble(lower_nibble, 1); // Send lower nibble (DC=1 for data)
}

/**
 * @brief Initialize LCD in 4-bit mode via I2C
 * @param None
 * @retval None
 */
void CharLCD_Init() {
 HAL_Delay(50); // Wait for LCD power-on reset (>40ms)
 CharLCD_Write_Nibble(0x03, 0); // Function set: 8-bit mode (first attempt)
 HAL_Delay(5); // Wait >4.1ms
 CharLCD_Write_Nibble(0x03, 0); // Function set: 8-bit mode (second attempt)
 HAL_Delay(1); // Wait >100us
 CharLCD_Write_Nibble(0x03, 0); // Function set: 8-bit mode (third attempt)
 HAL_Delay(1); // Wait >100us
 CharLCD_Write_Nibble(0x02, 0); // Function set: switch to 4-bit mode
 CharLCD_Send_Cmd(0x28); // Function set: 4-bit, 2 lines, 5x8 font
 CharLCD_Send_Cmd(0x0C); // Display control: display on/cursor off/blink off
 CharLCD_Send_Cmd(0x06); // Entry mode: increment cursor, no shift
 CharLCD_Send_Cmd(0x01); // Clear display
 HAL_Delay(2); // Wait for clear display command
}

/**
 * @brief Write string to LCD at current cursor position
 * @param str: Pointer to null-terminated string
 * @retval None
 */
void CharLCD_Write_String(char *str) {
 while (*str) { // Loop until null terminator/end of the string
 CharLCD_Send_Data(*str++); // Send each character and increment pointer
 }
}

/**
 * @brief Set cursor position on LCD
 * @param row: Row number (0 or 1 for 2-line display)
 * @param column: Column number (0 to display width - 1)
 * @retval None
 */
void CharLCD_Set_Cursor(uint8_t row, uint8_t column) {
 uint8_t address;
 switch (row) {
 case 0:
 address = 0x00; break; // First line starts at address 0x00
 case 1:
 address = 0x40; break; // Second line starts at address 0x40
 default:
 address = 0x00; // Default to first line for invalid row
 }
 address += column; // Add column offset
 CharLCD_Send_Cmd(0x80 | address); // Set DDRAM address command (0x80 + address)
}

/**
 * @brief Clear LCD display and return cursor to home position
 * @param None
 * @retval None
 */
void CharLCD_Clear(void) {
 CharLCD_Send_Cmd(0x01); // Clear display command
 HAL_Delay(2); // Wait for command execution
}

/**
 * @brief Convert a decimal number into its binary equivalent
 * @param int dec
 * @retval int bin
 */
int binary_conversion(int dec) {
    int bin = 0;
    int place = 1;

    while (dec != 0) {
        int remainder = dec % 2; // modulo. 1 = remainder, 0 = no remainder
        bin += remainder * place; // adds the 1 or 0 to bin
        place *= 10; // acts as << by multiplying 1*10, 10*10, 10*100...
        dec /= 2; // decrement the number
    }

    return bin;
}

/**
 * @brief Generate two random numbers for binary addition challenge
 * @param None
 * @retval int random_answer
 */
int get_binary_numbers () {

	// get two random numbers that are each between 0 an 8
	int random_num1 = (rand() % (random_upper - random_lower + 1)) + random_lower;
	int random_num2 = (rand() % (random_upper - random_lower + 1)) + random_lower;
	int random_answer = random_num1 + random_num2;
		if (random_num1 == 8 && random_num2 == 8) { random_num2 -= 1; }	// ensures final value is < 16
	int one = binary_conversion(random_num1);	// change each number to binary
	int two = binary_conversion(random_num2);

	// print binary addition to the LCD1602 screen
	char cast_num_to_string[16];
	CharLCD_Set_Cursor(0, 0);
	sprintf(cast_num_to_string, "%04d + %04d =        ", one, two);	// clears and replaces the top line of the screen
	CharLCD_Write_String(cast_num_to_string);

	return random_answer;
}

/**
 * @brief Receive user input and compare it to random_answer
 * @param int correct_answer
 * @retval bool user_answer == correct_answer
 */
int get_user_answer(int correct_answer) {

	int user_answer = 0;
	collecting = true; // label for understanding collecting user input through number pad

		while (collecting) {
			show_timer = true; // makes the timer visible in the bottom right corner

			if (button_pressed) {		// for the test light
				button_pressed = false; // turns off the light
				CharLCD_Set_Cursor(1, 0);

				if (last_key <= 9) {
					user_answer = user_answer * 10 + last_key;	// gets user number, shifts number(s) if another number is entered

					// cast the number to a string and print to screen
					char digit_str[6];
					sprintf(digit_str, "%d", user_answer);
					CharLCD_Write_String(digit_str);	// print the number to screen
				}
				// enter number/end user input with key 'A'
				else if (last_key == 10) {
					show_timer = false;		// stops the countdown
					collecting = false; 	// stops taking user input
				}
				// resets user input
				else if (last_key == 12) {				// key 'C'
					user_answer = 0; 					// user input reset to 0
					CharLCD_Set_Cursor(1, 0); 			// resets the answer line display
					CharLCD_Write_String("        ");	// clears the line
				}
			}
		}
			// comparison returns true
			if (user_answer == correct_answer) {
				show_timer = false;
				collecting = false;
				CharLCD_Clear();
				CharLCD_Write_String("Correct!");
				timer_count = 0;	// reset the timer variables
				timer = 11;

			}
			// comparison returns false
			else {
				show_timer = false;
				collecting = false;
				CharLCD_Clear();
				char feedback[16];
				sprintf(feedback, "Wrong! Ans: %d", correct_answer);
				CharLCD_Write_String(feedback);
			}

	// move the countdown timer to here. If answer not given in time limit then print 'time's up'
	return (user_answer == correct_answer ? 1 : 0);
}

/**
 * @brief Prints the user entered decimal number and binary equivalent to the screen
 * @param None
 * @retval None
 */
void PrintToLCD1602(void) {

	// Read data
	int d_b = binary_conversion(last_key); // convert the respective number to binary

	// Cast the 'last_key' global variable to a string for CharLCD_Write_String to work/take a string
	char cast_key_to_str[2];
	cast_key_to_str[0] = (char) (last_key + '0');
	cast_key_to_str[1] = '\0';

	// Cast the binary equivalent to a string as well
	char cast_binary_to_string[5];
	sprintf(cast_binary_to_string, "%04d", d_b);
	// Print both to the screen
	CharLCD_Set_Cursor(0, 0);
	CharLCD_Write_String("Bin: ");
	CharLCD_Write_String(cast_binary_to_string);
	CharLCD_Set_Cursor(1, 0);
	CharLCD_Write_String("Dec: ");
	CharLCD_Write_String(cast_key_to_str);

}

/**
 * @brief Checks for an interrupt signal from user input to restart the program
 * @param uint16_t GPIO_Pin
 * @retval None
 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
	// Check if the interrupt was on the Restart Button pin
	if (GPIO_Pin == RESTART_PROGRAM_Pin) {

		// Reset system
		binary_number = 0;
		button_pressed = false;
		last_key = 0;
	}

	// Check if the interrupt was on the Data Available Pin
	 if (GPIO_Pin == DATA_AVAILABLE_Pin) {
		// Turn on LED2 to show key press detected
		HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, 1); // Turn on LD2 (AKA LED2)
		last_key = keypad_decode();
		button_pressed = true;

		// wait for user to release key, then turn off LED2
		while (HAL_GPIO_ReadPin(DATA_AVAILABLE_GPIO_Port, DATA_AVAILABLE_Pin) == GPIO_PIN_SET);
		HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, 0); // Turn off LD2 (LED2)

		}
	}

/**
 * @brief Maps out the number pad and enables accurate user input
 * @param None
 * @retval None
 */
uint8_t keypad_decode() {

	unsigned char key = 0x0;
	unsigned char data = 0b0000;

	// read the data pins and combine into the 4-bit value: D3_D2_D1_D0
	data = HAL_GPIO_ReadPin(DATA3_GPIO_Port, DATA3_Pin); 				// read D3
	data = (data << 1) | HAL_GPIO_ReadPin(DATA2_GPIO_Port, DATA2_Pin);	// shift left once, add D2
	data = (data << 1) | HAL_GPIO_ReadPin(DATA1_GPIO_Port, DATA1_Pin);	// shift left once more, add D1
	data = (data << 1) | HAL_GPIO_ReadPin(DATA0_GPIO_Port, DATA0_Pin);	// shift left last time, add D0

	// Keypad map:
	// 1 2 3 A
	// 4 5 6 B
	// 7 8 9 C
	// E 0 F D, where E is * and F is #

	switch (data) {
      case 0x0:
         key = 0x1;
         break;
      case 0x1:
         key = 0x2;
         break;
      case 0x2:
         key = 0x3;
         break;
      case 0x3:
         key = 0xa;
         break;
      case 0x4:
         key = 0x4;
         break;
      case 0x5:
         key = 0x5;
         break;
      case 0x6:
         key = 0x6;
         break;
      case 0x7:
         key = 0xb;
         break;
      case 0x8:
         key = 0x7;
         break;
      case 0x9:
         key = 0x8;
         break;
      case 0xA:
         key = 0x9;
         break;
      case 0xB:
         key = 0xc;
         break;
      case 0xC:
         key = 0xe;
         break;
      case 0xD:
         key = 0x0;
         break;
      case 0xE:
         key = 0xf;
         break;
      case 0xF:
         key = 0xd;
         break;
	}

	return key;
}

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
