/**
  ******************************************************************************
  * @file    Project/STM32F10x_StdPeriph_Template/stm32f10x_it.c 
  * @author  MCD Application Team
  * @version V3.5.0
  * @date    08-April-2011
  * @brief   Main Interrupt Service Routines.
  *          This file provides template for all exceptions handler and 
  *          peripherals interrupt service routine.
  ******************************************************************************
  * @attention
  *
  * THE PRESENT FIRMWARE WHICH IS FOR GUIDANCE ONLY AIMS AT PROVIDING CUSTOMERS
  * WITH CODING INFORMATION REGARDING THEIR PRODUCTS IN ORDER FOR THEM TO SAVE
  * TIME. AS A RESULT, STMICROELECTRONICS SHALL NOT BE HELD LIABLE FOR ANY
  * DIRECT, INDIRECT OR CONSEQUENTIAL DAMAGES WITH RESPECT TO ANY CLAIMS ARISING
  * FROM THE CONTENT OF SUCH FIRMWARE AND/OR THE USE MADE BY CUSTOMERS OF THE
  * CODING INFORMATION CONTAINED HEREIN IN CONNECTION WITH THEIR PRODUCTS.
  *
  * <h2><center>&copy; COPYRIGHT 2011 STMicroelectronics</center></h2>
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "stm32f10x_it.h"

/** @addtogroup STM32F10x_StdPeriph_Template
  * @{
  */

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/* Private function prototypes -----------------------------------------------*/
/* Private functions ---------------------------------------------------------*/

/******************************************************************************/
/*            Cortex-M3 Processor Exceptions Handlers                         */
/******************************************************************************/

/**
  * @brief  This function handles NMI exception.
  * @param  None
  * @retval None
  */
void NMI_Handler(void)
{
}

/**
  * @brief  This function handles Hard Fault exception.
  * @param  None
  * @retval None
  */
void HardFault_Handler(void)
{
  /* Go to infinite loop when Hard Fault exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles Memory Manage exception.
  * @param  None
  * @retval None
  */
void MemManage_Handler(void)
{
  /* Go to infinite loop when Memory Manage exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles Bus Fault exception.
  * @param  None
  * @retval None
  */
void BusFault_Handler(void)
{
  /* Go to infinite loop when Bus Fault exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles Usage Fault exception.
  * @param  None
  * @retval None
  */
void UsageFault_Handler(void)
{
  /* Go to infinite loop when Usage Fault exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles SVCall exception.
  * @param  None
  * @retval None
  */
void SVC_Handler(void)
{
}

/**
  * @brief  This function handles Debug Monitor exception.
  * @param  None
  * @retval None
  */
void DebugMon_Handler(void)
{
}

/**
  * @brief  This function handles PendSVC exception.
  * @param  None
  * @retval None
  */
void PendSV_Handler(void)
{
}



/******************************************************************************/
/*                 STM32F10x Peripherals Interrupt Handlers                   */
/*  Add here the Interrupt Handler for the used peripheral(s) (PPP), for the  */
/*  available peripheral interrupt handler's name please refer to the startup */
/*  file (startup_stm32f10x_xx.s).                                            */
/******************************************************************************/

/**
  * @brief  This function handles PPP interrupt request.
  * @param  None
  * @retval None
  */
/*void PPP_IRQHandler(void)
{
}*/

/**
  * @}
  */ 


/******************* (C) COPYRIGHT 2011 STMicroelectronics *****END OF FILE****/

#include "stm32f10x.h"
#include "bsp.h"
#include "util_systick.h"

extern Motor_t motor;


// =====================================================================
// 定时器中断服务函数 → PWM 每发一个脉冲就进来一次 +1
// =====================================================================
void TIM2_IRQHandler(void)
{
    if(TIM_GetITStatus(TIM2, TIM_IT_Update) != RESET)
    {
        motor.Pulse_Count++; // 每产生一个PWM脉冲，计数器 +1
        if (motor.Pulse_Count >= motor.Pulse_Max) {
            motor.Pulse_Count = 0; // 重置计数器
            motor.Laps_count++; // 转圈计数 +1
      if (motor.Laps_count >= 3) { // 三圈测试一次
                motor.Motor_Flag = 1; // 到达位置
            }
        }
        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
    }
}

// ============================ end of motor PWM =========================================

// =====================================================================
// 外部中断服务函数 → 限位开关被触发时进来一次
// =====================================================================
void EXTI15_10_IRQHandler(void) {
    if (EXTI_GetITStatus(EXTI_Line13) != RESET) {
        limit_switch_exti_triggered = 1; // 标记限位开关被触发
        EXTI_ClearITPendingBit(EXTI_Line13); // 清除中断标志
    }
    if (EXTI_GetITStatus(EXTI_Line14) != RESET) {
        limit_switch_exti_triggered = 1; // 标记限位开关被触发
        EXTI_ClearITPendingBit(EXTI_Line14); // 清除中断标志
    }
}


/**
  * @brief  This function handles SysTick Handler.
  * @param  None
  * @retval None
  */
#define DETECTION_NUM 20
#define ACCEPTION_MIN_NUM 18

void SysTick_Handler(void) // 1ms 中断一次
{
    tick_count++; // 系统滴答计数器 +1

    // =========== start of lw ==================
    // limit switch part
    static uint8_t lw_count = 0;
    static uint8_t lw_pin_status_count = 0;

    if (limit_switch_exti_triggered == 1) {
        lw_count++;

        // 检测lw是否为0
        if (limit_switch_get_state(RIGHT_LIMIT_SWITCH) == 0 || limit_switch_get_state(LEFT_LIMIT_SWITCH) == 0) {
            lw_pin_status_count++;
        }

        if (lw_count >= DETECTION_NUM && lw_pin_status_count >= ACCEPTION_MIN_NUM) {
            limit_switch_triggered = 1;
            limit_switch_exti_triggered = 0;
            lw_count = 0;
            lw_pin_status_count = 0;
        } else if (lw_count >= DETECTION_NUM) {
            // 去抖失败，结束本轮检测，等待下一次 EXTI
            limit_switch_exti_triggered = 0;
            lw_count = 0;
            lw_pin_status_count = 0;
        }
      } else {
        // 非检测窗口，保持计数归零，避免历史数据污染
        lw_count = 0;
        lw_pin_status_count = 0;
    }

    // ============ end of lw ===========
}

/*USART1*/
// 中断服务函数
void USART1_IRQHandler(void) {
    if (USART_GetITStatus(USART1, USART_IT_IDLE) != RESET)
    {
        // 清除IDLE中断标志
        uint32_t temp;
        temp = USART1->SR; // 读取SR寄存器
        temp = USART1->DR; // 读取DR寄存器，完成清除
        (void)temp; // 防止编译器优化掉

        // 关闭DMA，获取接收数据长度，处理数据
        DMA_Cmd(SENSOR_DMA_RX_CHANNEL, DISABLE);
        sensor_state.count = SENSOR_DMA_RX_BUFFER_SIZE - DMA_GetCurrDataCounter(SENSOR_DMA_RX_CHANNEL);
        sensor_state.re_flag = 1; // 设置接收完成标志
    }
}

void USART3_IRQHandler(void) {
    if (USART_GetITStatus(USART3, USART_IT_IDLE) != RESET)
    {
        // 清除IDLE中断标志
        uint32_t temp;
        temp = USART3->SR; // 读取SR寄存器
        temp = USART3->DR; // 读取DR寄存器，完成清除
        (void)temp; // 防止编译器优化掉

        // 关闭DMA，获取接收数据长度，处理数据
        DMA_Cmd(USART_OUT_DATA_DMA_RX_CHANNEL, DISABLE);
        usart_out_data_state.count = USART_OUT_DATA_RX_BUF_SIZE - DMA_GetCurrDataCounter(USART_OUT_DATA_DMA_RX_CHANNEL);
        usart_out_data_state.re_flag = 1; // 设置接收完成标志
    }
}
