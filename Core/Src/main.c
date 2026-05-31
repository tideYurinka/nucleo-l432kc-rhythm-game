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
#include "dac.h"
#include "dma.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "oled.h"
#include "oled_rot.h"
#include "key.h"
#include "led.h"
#include "game.h"
#include "audio.h"
#include <stdio.h>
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
enum {
  MENU,
  GAME,
  SETTING,
} state = MENU;
uint8_t menu_count = 2;
uint8_t menu_index = 0;
float g_speed = 5.0f;
uint8_t g_difficulty = 0;
uint8_t g_multi_note = 0;
uint16_t g_bpm = 120;
uint16_t g_note_count = 50;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* W25Qx debug removed - Flash not verified */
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
  MX_DMA_Init();
  MX_USART2_UART_Init();
  MX_DAC1_Init();
  MX_I2C1_Init();
  MX_USART1_UART_Init();
  MX_TIM1_Init();
  MX_TIM6_Init();
  MX_TIM7_Init();
  /* USER CODE BEGIN 2 */
  HAL_TIM_Base_Start_IT(&htim6);  // 启动定时器中断
  OLED_Init();
  
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  ROT_Clear();
  ROT_ShowString6x8(0, 40, "Welcome to");
  ROT_ShowString6x8(0, 50, "STM32 DX");
  ROT_Update();
  HAL_Delay(1000);
  ROT_Clear();
  ROT_Update();

  Key_Reset();
  
  while (1)
  {
    switch(state){
      case MENU:
      {
        static uint8_t last_menu_index = 0xFF;
        if (last_menu_index != menu_index)
        {
          ROT_Clear();
          ROT_ShowString6x8(2, 8, "STM32 DX");
          if (menu_index == 0)
          {
            ROT_ShowString6x8(0, 28, ">START<");
            ROT_ShowString6x8(0, 40, " SETTING");
          }
          else
          {
            ROT_ShowString6x8(0, 28, " START");
            ROT_ShowString6x8(0, 40, ">SETTING<");
          }
          ROT_ShowString6x8(0, 118, "12345:Sel");
          ROT_Update();
          last_menu_index = menu_index;
        }

        if(Key_Check(KEY1, KEY_DOWN)) {
          Audio_Play(SOUND_CLICK);
          if(menu_index == 0)
            menu_index = menu_count - 1;
          else
            menu_index--;
        }
        else if(Key_Check(KEY2, KEY_DOWN)) {
          Audio_Play(SOUND_CLICK);
          menu_index++;
          if(menu_index >= menu_count) menu_index = 0;
        }
        else if(Key_Check(KEY3, KEY_DOWN) || Key_Check(KEY4, KEY_DOWN) || Key_Check(KEY5, KEY_DOWN)) {
          Audio_Play(SOUND_CLICK);
          if (menu_index == 0) {
            state = GAME;
            game_state = GAME_INIT;
          } else {
            state = SETTING;
          }
          last_menu_index = 0xFF;
        }
        
        break;
      }
      case GAME:
      {
        static uint32_t last_frame_tick = 0;
        static uint8_t  result_drawn = 0;

        if (game_state == GAME_INIT)
        {
          Game_Init();
          last_frame_tick = HAL_GetTick();
          result_drawn = 0;
        }
        else if (game_state == GAME_PLAY)
        {
          if (Key_Check(KEY1, KEY_DOWN)) Game_Judge(0);
          if (Key_Check(KEY2, KEY_DOWN)) Game_Judge(1);
          if (Key_Check(KEY3, KEY_DOWN)) Game_Judge(2);
          if (Key_Check(KEY4, KEY_DOWN)) Game_Judge(3);
          if (Key_Check(KEY1, KEY_LONG) || Key_Check(KEY2, KEY_LONG) ||
              Key_Check(KEY3, KEY_LONG) || Key_Check(KEY4, KEY_LONG) ||
              Key_Check(KEY5, KEY_DOWN))
          {
            /* Force quit: mark as failed */
            Audio_Play(SOUND_CLICK);
            game_failed = 1;
            game_state = GAME_RESULT;
          }

          /* ~50fps game loop (depends on I2C speed; use 400kHz for best results) */
          if (HAL_GetTick() - last_frame_tick >= 20)
          {
            Game_Update((int32_t)(HAL_GetTick() - last_frame_tick));
            Game_Render();
            last_frame_tick = HAL_GetTick();
          }

          /* Check if game ended internally */
          if (Game_IsFinished() && !result_drawn)
          {
            game_state = GAME_RESULT;
          }
        }
        else if (game_state == GAME_RESULT)
        {
          if (!result_drawn)
          {
            Game_DrawResult();
            Audio_Play(game_failed ? SOUND_FAIL : SOUND_CLEAR);
            result_drawn = 1;
          }
          if (Key_Check(KEY1, KEY_LONG) || Key_Check(KEY2, KEY_LONG) ||
              Key_Check(KEY3, KEY_LONG) || Key_Check(KEY4, KEY_LONG) ||
              Key_Check(KEY5, KEY_DOWN))
          {
            state = MENU;
            result_drawn = 0;
            Key_Reset();  /* clear held keys to avoid menu mis-trigger */
          }
        }
        break;
      }
      case SETTING:
      {
        static uint8_t setting_select = 0;
        static uint8_t last_select = 0xFF;
        static uint8_t last_speed_val = 0xFF;
        static uint8_t last_diff = 0xFF;
        static uint8_t last_multi = 0xFF;
        static uint16_t last_bpm = 0xFFFF;
        static uint16_t last_note = 0xFFFF;
        const char *diff_name[] = {"Quar", "Eigh", "16th"};
        const uint8_t item_count = 5;

        uint8_t cur_speed = (uint8_t)(g_speed * 10);

        /* Detect any value change */
        uint8_t need_refresh =
            (last_speed_val != cur_speed) ||
            (last_diff != g_difficulty) ||
            (last_multi != g_multi_note) ||
            (last_bpm != g_bpm) ||
            (last_note != g_note_count) ||
            (last_select != setting_select);

        if (need_refresh)
        {
          char sel_prefix[5][32];
          uint8_t s;

          ROT_Clear();
          ROT_ShowString6x8(4, 0, "=Setting=");

          /* Build all 5 item strings with ">" prefix on selected */
          for (s = 0; s < item_count; s++)
          {
            switch (s)
            {
              case 0:  snprintf(sel_prefix[s], 32, "%cSpd:%.1f", (s == setting_select) ? '>' : ' ', (double)g_speed); break;
              case 1:  snprintf(sel_prefix[s], 32, "%cDif:%s",  (s == setting_select) ? '>' : ' ', diff_name[g_difficulty]); break;
              case 2:  snprintf(sel_prefix[s], 32, "%cMul:%s",  (s == setting_select) ? '>' : ' ', g_multi_note ? "On" : "Off"); break;
              case 3:  snprintf(sel_prefix[s], 32, "%cBPM:%d",  (s == setting_select) ? '>' : ' ', g_bpm); break;
              case 4:  snprintf(sel_prefix[s], 32, "%cNot:%d",  (s == setting_select) ? '>' : ' ', g_note_count); break;
            }
          }

          /* Show all 5 items */
          for (s = 0; s < item_count; s++)
          {
            ROT_ShowString6x8(0, 14 + (int16_t)s * 10, sel_prefix[s]);
          }

          ROT_ShowString6x8(0, 106, "12Select");
          ROT_ShowString6x8(0, 114, "34+-  5Back");
          ROT_Update();

          last_speed_val = cur_speed;
          last_diff = g_difficulty;
          last_multi = g_multi_note;
          last_bpm = g_bpm;
          last_note = g_note_count;
          last_select = setting_select;
        }

        if (Key_Check(KEY1, KEY_DOWN))
        {
          Audio_Play(SOUND_CLICK);
          setting_select = (setting_select == 0) ? (item_count - 1) : (setting_select - 1);
        }
        else if (Key_Check(KEY2, KEY_DOWN))
        {
          Audio_Play(SOUND_CLICK);
          setting_select = (setting_select + 1) % item_count;
        }
        else if (Key_Check(KEY3, KEY_DOWN) || Key_Check(KEY3, KEY_REPEAT))
        {
          if (Key_Check(KEY3, KEY_DOWN)) Audio_Play(SOUND_CLICK);
          if (setting_select == 0)
          {
            if (g_speed > 1.0f) g_speed -= 0.1f;
          }
          else if (setting_select == 1)
          {
            if (g_difficulty > 0) g_difficulty--;
          }
          else if (setting_select == 2)
          {
            g_multi_note = !g_multi_note;
          }
          else if (setting_select == 3)
          {
            if (g_bpm > 60) g_bpm -= 10;
          }
          else
          {
            if (g_note_count > 20) g_note_count -= 10;
          }
        }
        else if (Key_Check(KEY4, KEY_DOWN) || Key_Check(KEY4, KEY_REPEAT))
        {
          if (Key_Check(KEY4, KEY_DOWN)) Audio_Play(SOUND_CLICK);
          if (setting_select == 0)
          {
            if (g_speed < 10.0f) g_speed += 0.1f;
          }
          else if (setting_select == 1)
          {
            if (g_difficulty < 2) g_difficulty++;
          }
          else if (setting_select == 2)
          {
            g_multi_note = !g_multi_note;
          }
          else if (setting_select == 3)
          {
            if (g_bpm < 240) g_bpm += 10;
          }
          else
          {
            if (g_note_count < 200) g_note_count += 10;
          }
        }
        else if (Key_Check(KEY5, KEY_DOWN))
        {
          Audio_Play(SOUND_CLICK);
          state = MENU;
          last_select = 0xFF;
          last_speed_val = 0xFF;
          last_diff = 0xFF;
          last_multi = 0xFF;
          last_bpm = 0xFFFF;
          last_note = 0xFFFF;
        }
        break;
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
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure LSE Drive Capability
  */
  HAL_PWR_EnableBkUpAccess();
  __HAL_RCC_LSEDRIVE_CONFIG(RCC_LSEDRIVE_LOW);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_LSE|RCC_OSCILLATORTYPE_MSI;
  RCC_OscInitStruct.LSEState = RCC_LSE_ON;
  RCC_OscInitStruct.MSIState = RCC_MSI_ON;
  RCC_OscInitStruct.MSICalibrationValue = 0;
  RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_6;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_MSI;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 40;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV7;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }

  /** Enable MSI Auto calibration
  */
  HAL_RCCEx_EnableMSIPLLMode();
}

/* USER CODE BEGIN 4 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance == TIM6)  // 检查是否是TIM6的中断
  {
    Key_Tick();   // 按键扫描
    LED_Tick();   // LED闪烁计时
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
