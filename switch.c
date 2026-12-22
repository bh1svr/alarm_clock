#include "alarm_clock.h"
#include <stdbool.h>

void BOARD_SW2_IRQ_HANDLER(void)
{
    GPIO_GpioClearInterruptFlags(BOARD_SW2_GPIO, 1U << BOARD_SW2_GPIO_PIN);
    /*蜂鸣器正在响，此时按键关掉蜂鸣器*/
    if (is_beeping)
    {
        is_beeping = false;
    }
    /*平时做闹钟开关*/
    else
    {
        is_alarm_enabled = !is_alarm_enabled;
    }

    if (current_disp_mode == DISP_ALARM_TM)
    {
        switch (digit_editing)
        {
            case 0:    /*刚刚进入闹钟编辑模式，按一下SW2进入第一位编辑状态*/
                digit_editing = 1;
                alarm_hour_editing = alarm_hour;
                alarm_min_editing  = alarm_min;
                break;
            case 1:
                alarm_hour_editing += 10;
                if (alarm_hour_editing >= 30)
                {
                    alarm_hour_editing -= 30;
                }
                break;
            case 2:
                alarm_hour_editing++;
                if (alarm_hour_editing >= 24)
                {
                    alarm_hour_editing = 20;
                }
                break;
            case 3:
                alarm_min_editing += 10;
                if (alarm_hour_editing >= 60)
                {
                    alarm_hour_editing -= 60;
                }
                break;
            case 4:
                alarm_min_editing++;
                if (alarm_hour_editing >= 60)
                {
                    alarm_hour_editing = 50;
                }
                break;
        }
    }
    SDK_ISR_EXIT_BARRIER;
}

void BOARD_SW3_IRQ_HANDLER(void)
{
    GPIO_GpioClearInterruptFlags(BOARD_SW3_GPIO, 1U << BOARD_SW3_GPIO_PIN);
    /*在闹钟时间编辑模式下，每按一下SW3，则编辑的位数向右移一位*/
    if ((current_disp_mode == DISP_ALARM_TM) && (digit_editing > 0) && (digit_editing <= 4))
    {
        digit_editing++;
        cycle = 0;    /*cycle用于控制LED字符闪烁，每次按下SW3,闪烁的字符右移一位*/
    }
    else
    {
        current_disp_mode = (current_disp_mode + 1) % DISP_MAX;
    }
    SDK_ISR_EXIT_BARRIER;
}

