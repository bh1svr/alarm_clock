#include "alarm_clock.h"
#include <stdbool.h>
#include "switch.h"

void init_pin_switch()
{
    gpio_pin_config_t gpio1_pin100_config = {
        .pinDirection = kGPIO_DigitalInput,
        .outputLogic = 0U
    };
    /* Initialize GPIO functionality on pin PIO1_7 (pin 100)  */
    GPIO_PinInit(GPIO1, 7U, &gpio1_pin100_config);

    const port_pin_config_t port1_7_pin100_config = {/* Internal pull-up/down resistor is disabled */
                                                     kPORT_PullDisable,
                                                     /* Low internal pull resistor value is selected. */
                                                     kPORT_LowPullResistor,
                                                     /* Fast slew rate is configured */
                                                     kPORT_FastSlewRate,
                                                     /* Passive input filter is disabled */
                                                     kPORT_PassiveFilterDisable,
                                                     /* Open drain output is disabled */
                                                     kPORT_OpenDrainDisable,
                                                     /* Low drive strength is configured */
                                                     kPORT_LowDriveStrength,
                                                     /* Normal drive strength is configured */
                                                     kPORT_NormalDriveStrength,
                                                     /* Pin is configured as P1_7 */
                                                     kPORT_MuxAlt0,
                                                     /* Digital input enabled */
                                                     kPORT_InputBufferEnable,
                                                     /* Digital input is not inverted */
                                                     kPORT_InputNormal,
                                                     /* Pin Control Register fields [15:0] are not locked */
                                                     kPORT_UnlockRegister};
    /* PORT1_7 (pin 100) is configured as P1_7 */
    PORT_SetPinConfig(PORT1, 7U, &port1_7_pin100_config);

}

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

