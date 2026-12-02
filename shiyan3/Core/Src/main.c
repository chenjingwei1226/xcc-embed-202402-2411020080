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
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
//int16_t breath_step = 2;//4
extern TIM_HandleTypeDef htim6;
extern TIM_HandleTypeDef htim10;

// 模式定义：0常亮，1闪烁，2呼吸
#define MODE_ON        0
#define MODE_BLINK     1
#define MODE_BREATH    2
volatile uint8_t led_mode = MODE_ON;   // 默认上电常亮

volatile uint8_t key_flag = 0;         // EXTI中断标记：有按键候选边沿
uint32_t tick_1ms = 0;                 // TIM6提供的1ms全局节拍

// 按键消抖状态机
uint8_t key_state = 0;
uint32_t key_tick = 0;
#define KEY_FILTER_TIME 20    // 消抖20ms

// 灯效参数
uint16_t ccr_val = 800;
int16_t breath_step = 4;    // 呼吸步长：+4 / -4
uint32_t breath_tick = 0;
#define BREATH_UPDATE_INTERVAL 5   // 每5ms更新一次CCR
uint32_t blink_tick = 0;
#define BLINK_INTERVAL 500         // 闪烁翻转间隔500ms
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

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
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
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_TIM6_Init();
  MX_TIM10_Init();
  /* USER CODE BEGIN 2 */
	HAL_TIM_Base_Start_IT(&htim6);   // 启动TIM6 1ms更新中断
	HAL_TIM_PWM_Start(&htim10, TIM_CHANNEL_1); // 启动TIM10 CH1 PWM输出
  /* USER CODE END 2 */
/* USER CODE BEGIN WHILE */
while (1)
{
	// ========== 按键消抖 & 模式切换状态机 ==========
	if(key_flag == 1)
	{
		key_flag = 0;    // 清候选标志（临界区，简单场景）
		key_tick = tick_1ms;
		key_state = 1;
	}
	if(key_state == 1)
	{
		if(tick_1ms - key_tick >= KEY_FILTER_TIME)
		{
			// 20ms持续低电平，确认按下有效
			if(HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_0) == GPIO_PIN_RESET)
			{
				// 模式轮转：0→1→2→0
				led_mode++;
				if(led_mode > MODE_BREATH)
				{
					led_mode = MODE_ON;
				}
				// 切换模式时重置灯效计时和亮度
				breath_tick = tick_1ms;
				blink_tick = tick_1ms;
				ccr_val = 0;
				breath_step = 4;
				key_state = 2;  // 等待释放
			}
			else
			{
				key_state = 0; // 干扰抖动，放弃
			}
		}
	}
	else if(key_state == 2)
	{
		// 等待释放：20ms高电平，才允许下一次按键
		if(HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_0) == GPIO_PIN_SET)
		{
			if(tick_1ms - key_tick >= KEY_FILTER_TIME)
			{
				key_state = 0;
			}
		}
		else
		{
			key_tick = tick_1ms; // 按住不放，刷新计时，不会重复触发
		}
	}

	// ========== 三种灯效逻辑 ==========
	switch(led_mode)
	{
		case MODE_ON:
			ccr_val = 800;//0,200,400
			__HAL_TIM_SET_COMPARE(&htim10, TIM_CHANNEL_1, ccr_val);
			break;

		case MODE_BLINK:
			if(tick_1ms - blink_tick >= BLINK_INTERVAL)
			{
				blink_tick = tick_1ms;
				if(ccr_val == 800)
					ccr_val = 0;
				else
					ccr_val = 800;
				__HAL_TIM_SET_COMPARE(&htim10, TIM_CHANNEL_1, ccr_val);
			}
			break;

		case MODE_BREATH:
			if(tick_1ms - breath_tick >= BREATH_UPDATE_INTERVAL)
			{
				breath_tick = tick_1ms;
				ccr_val += breath_step;
				if(ccr_val >= 800)
				{
					ccr_val = 800;
					breath_step = -4;
				}
				if(ccr_val <= 0)
				{
					ccr_val = 0;
					breath_step = 4;
				}
				__HAL_TIM_SET_COMPARE(&htim10, TIM_CHANNEL_1, ccr_val);
			}
			break;
		default:
			led_mode = MODE_ON;
			break;
	}

}
/* USER CODE END WHILE */


    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */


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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 168;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	if(htim->Instance == TIM6)
	{
		tick_1ms++;   // 全局1ms节拍自增
	}
}
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	if(GPIO_Pin == GPIO_PIN_0)
	{
		key_flag = 1;  // 标记：有按键候选事件，交给主循环处理
	}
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
