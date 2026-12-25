#include "alarm_clock.h"
#include "flash.h"
#include "fsl_lpuart.h"
#include "fsl_debug_console.h"
#include "fsl_pwm.h"
#include "fsl_reset.h"
#include "gps_parser.h"
#include "i3c_master_read_sensor_p3t1755.h"
#include "led.h"
#include "pwm.h"
#include <stdbool.h>
#include "switch.h"
#include "uart.h"
/* P0_2  LPUART0_RX
 * P0_3  LPUART0_TX
 * P1_7  SW2
 * P1_14 LED_DIN
 * P3_1  LED_CS
 * P3_12 LED_RED
 * P3_20 LPUART1_RX
 * P3_21 LPUART1_TX
 * P3_31 LED_CLK*/
#define DEFAULT_DISP_MODE  DISP_MIN_TEMP
#define BOARD_LED_GPIO     BOARD_LED_RED_GPIO
#define BOARD_LED_GPIO_PIN BOARD_LED_RED_GPIO_PIN
#define BEEP_ON()            PWM_StartTimer(FLEXPWM0, kPWM_Control_Module_0);
#define BEEP_OFF()           PWM_StopTimer(FLEXPWM0, kPWM_Control_Module_0);

uint8_t alarm_hour;
uint8_t alarm_min;

extern int pwm_main(void);

volatile uint8_t alarm_hour_editing;
volatile  uint8_t alarm_min_editing;
volatile uint32_t cycle;
volatile display_mode_t current_disp_mode = DEFAULT_DISP_MODE;
volatile _Bool is_alarm_enabled;
volatile _Bool is_beeping;
volatile uint32_t gps_rand;
volatile uint8_t digit_editing;

static _Bool is_alarm_triggered = false;
static void display_time(uint8_t *time_to_show);
static void display_date(uint8_t *to_show);
static void display_min_temp(uint8_t *time_to_show);
static void display_alarm(uint8_t *to_show);
static void save_alarm(void);

void display_random(uint8_t *to_show)
{
    uint8_t temp;
    uint32_t random_dup = gps_rand;
    random_dup %= 99999999;
    uint32_t divider = 10000000;
    _Bool non_zero_showed = false;

    for (uint8_t i = 0; i < LED_CNT; i++)
    {
        temp = random_dup / divider;
        if (temp || non_zero_showed)
        {
            to_show[i] = temp;
            non_zero_showed = true;
        }
        else
        {
            to_show[i] = 0x0F;
        }
        random_dup %= divider;
        divider    /= 10;
    }    
}

static void update_display()
{
    static _Bool random_showed;
    uint8_t to_show[LED_CNT];
    switch (current_disp_mode)
    {
        case DISP_OFF:
            disable_led();
            random_showed = false;
            break;
        case DISP_MIN_TEMP:
            enable_led();
            display_min_temp(to_show);
            update_led(to_show);
            break;
        case DISP_TIME:
            enable_led();
            display_time(to_show);
            update_led(to_show);
            break;
        case DISP_RANDOM:
            if (!random_showed)
            {
                enable_led();
                display_random(to_show);
                random_showed = true;
                update_led(to_show);
            }
            break;
        case DISP_DATE:
            enable_led();
            display_date(to_show);
            update_led(to_show);
            break;
        case DISP_ALARM_TM:
            enable_led();
            display_alarm(to_show);
            update_led(to_show);
            break;
        default:
            break;
    }
}

static void display_alarm(uint8_t *to_show)
{
    _Bool blink_off = (cycle++ & 0xFFFF) < 0x8000 ? true : false;

    to_show[0] = BLANK;

    if ((digit_editing == 1) && blink_off)
    {
        to_show[1] = BLANK;
    }
    else if (digit_editing == 1)
    {
        to_show[1] = alarm_hour_editing / 10;
    }
    else
    {
        to_show[1] = alarm_hour / 10;
    }

    if ((digit_editing == 2) && blink_off)
    {
        to_show[2] = BLANK;
    }
    else if (digit_editing == 2)
    {
        to_show[2] = alarm_hour_editing % 10;
    }
    else
    {
        to_show[2] = alarm_hour % 10;
    }
    to_show[3] = BLANK;
    to_show[4] = BLANK;
    
    if ((digit_editing == 3) && blink_off)
    {
        to_show[5] = BLANK;
    }
    else if (digit_editing == 3)
    {
        to_show[5] = alarm_min_editing / 10;
    }
    else
    {
        to_show[5] = alarm_min / 10;
    }
    if ((digit_editing == 4) && blink_off)
    {
        to_show[6] = BLANK;
    }
    else if (digit_editing == 4)
    {
        to_show[6] = alarm_min_editing % 10;
    }
    else
    {
        to_show[6] = alarm_min % 10;
    }
    to_show[7] = BLANK;
}

static void display_date(uint8_t *to_show)
{
    uint8_t year_2digits;
    if (current_local_time.year >= 2000)
    {
        year_2digits = current_local_time.year - 2000;
    }
    else
    {
        year_2digits = current_local_time.year;
    }
    to_show[0] = year_2digits / 10;
    to_show[1] = (year_2digits % 10) | DOT;
    to_show[2] = current_local_time.month / 10;
    to_show[3] = (current_local_time.month % 10) | DOT;
    to_show[4] = current_local_time.day / 10;
    to_show[5] = current_local_time.day % 10;
    to_show[6] = BLANK;
    to_show[7] = (current_local_time.weekday == 0) ? 8 : current_local_time.weekday;
}

static void display_min_temp(uint8_t *time_to_show)
{
    uint8_t hour2 = current_local_time.hour / 10;
    if (hour2)
    {
        time_to_show[0] = hour2;
    }
    else
    {
        time_to_show[0]= BLANK;
    }
    uint8_t hour1 = current_local_time.hour % 10;
    if (current_local_time.second % 2)
    {
        time_to_show[1] = hour1 | DOT;
    }
    else
    {
        time_to_show[1] = hour1;
    }
    time_to_show[2] = current_local_time.minute / 10;
    time_to_show[3] = current_local_time.minute % 10;
    time_to_show[4] = BLANK;
    int16_t temp = get_temp_x10();      /* 单位0.1°C，已舍入，无需round */
    time_to_show[5] = temp / 100;
    temp      %= 100;
    time_to_show[6] = (temp / 10) | DOT;
    time_to_show[7] = temp % 10;
}

static void display_time(uint8_t *time_to_show)
{
    uint8_t hour2 = current_local_time.hour / 10;
    if (hour2)
    {
        time_to_show[0] = hour2;
    }
    else
    {
        time_to_show[0]= BLANK;
    }
    time_to_show[1] = current_local_time.hour % 10;
    time_to_show[2] = BLANK;
    time_to_show[3] = current_local_time.minute / 10;
    time_to_show[4] = current_local_time.minute % 10;
    time_to_show[5] = BLANK;
    time_to_show[6] = current_local_time.second / 10;
    time_to_show[7] = current_local_time.second % 10;
}

static void alarm_clock_check()
{
    // 当达到闹钟时间时
    if (current_local_time.hour == alarm_hour && current_local_time.minute == alarm_min)
    {       
        if (is_alarm_triggered)
        {
            return;
        }
        if (is_alarm_enabled)
        {
            is_beeping = true;
        }
        is_alarm_triggered = true;
        current_disp_mode = DEFAULT_DISP_MODE;
    }
    /*每天凌晨1:30及工作日7:30关闭LED*/
    else if (  (current_local_time.hour == 1 && current_local_time.minute == 29 && current_local_time.second == 0)
            ||   ((current_local_time.hour == 7 && current_local_time.minute == 29 && current_local_time.second == 0)
              && (current_local_time.weekday >= 1 && current_local_time.weekday <= 5)
                 )
            )
    {
        current_disp_mode = DISP_OFF;
    }
    /*每个工作日18:30打开LED*/
    else if ((current_local_time.hour == 18 && current_local_time.minute == 30 && current_local_time.second == 0)
              && (current_local_time.weekday >= 1 && current_local_time.weekday <= 5)
            )
    {
        current_disp_mode = DEFAULT_DISP_MODE;
    }
    else
    {
        if (is_alarm_triggered)
        {
            /*刚刚触发了闹钟*/
            is_alarm_triggered = false;
            
            // 1. 周五闹钟响完后自动 disable 的逻辑
            if ((current_local_time.weekday == 5) || (current_local_time.weekday == 6))    /*周五、周六,明天这个时间闹钟默认不响*/
            {
                is_alarm_enabled = false;
            }
            /*周六、周日或周一至周五人为关掉了闹钟*/
            else if (current_local_time.weekday < 5)    /*周日~周四,明天这个时间闹钟默认要响*/
            {
                is_alarm_enabled = true;
            }

            if (is_beeping)
            {
                is_beeping = false;
            }
        }
    }
}

static void self_test()
{
    LED_RED_ON();
    BEEP_ON();
    SDK_DelayAtLeastUs(1e5, SDK_DEVICE_MAXIMUM_CPU_CLOCK_FREQUENCY);
    BEEP_OFF();
    LED_RED_OFF();
}

void init_clock_reset()
{
    CLOCK_EnableClock(kCLOCK_GateGPIO0);
    CLOCK_EnableClock(kCLOCK_GateGPIO1);
    /* GPIO3: Peripheral clock is enabled */
    CLOCK_EnableClock(kCLOCK_GateGPIO3);
    /* PORT0: Peripheral clock is enabled */
    CLOCK_EnableClock(kCLOCK_GatePORT0);
    /* PORT0: Peripheral clock is enabled */
    CLOCK_EnableClock(kCLOCK_GatePORT1);
    /* PORT2: Peripheral clock is enabled */
    CLOCK_EnableClock(kCLOCK_GatePORT2);
    /* PORT3: Peripheral clock is enabled */
    CLOCK_EnableClock(kCLOCK_GatePORT3);
    
    RESET_ReleasePeripheralReset(kGPIO0_RST_SHIFT_RSTn);
    RESET_ReleasePeripheralReset(kGPIO1_RST_SHIFT_RSTn);
    /* GPIO3 peripheral is released from reset */
    RESET_ReleasePeripheralReset(kGPIO3_RST_SHIFT_RSTn);
    /* PORT0 peripheral is released from reset */
    RESET_ReleasePeripheralReset(kPORT0_RST_SHIFT_RSTn);
    RESET_ReleasePeripheralReset(kPORT1_RST_SHIFT_RSTn);
    /* PORT2 peripheral is released from reset */
    RESET_ReleasePeripheralReset(kPORT2_RST_SHIFT_RSTn);
    /* PORT3 peripheral is released from reset */
    RESET_ReleasePeripheralReset(kPORT3_RST_SHIFT_RSTn);
}

int main(void)
{
    init_clock_reset();
    init_pin_switch();
    BOARD_InitBootClocks();
    init_lpuart0();
    init_lpuart1();
    
    /* Define the init structure for the output LED pin*/
    gpio_pin_config_t led_config = {
        kGPIO_DigitalOutput,
        0,
    };
    /* Define the init structure for the input switch pin */
    gpio_pin_config_t sw_config = {
        kGPIO_DigitalInput,
        0,
    };

    /* Init output LED GPIO. */
    GPIO_PinInit(BOARD_LED_GPIO, BOARD_LED_GPIO_PIN, &led_config);

    GPIO_SetPinInterruptConfig(BOARD_SW2_GPIO, BOARD_SW2_GPIO_PIN, kGPIO_InterruptFallingEdge);
    EnableIRQ(BOARD_SW2_IRQ);
    GPIO_PinInit(BOARD_SW2_GPIO, BOARD_SW2_GPIO_PIN, &sw_config);

    GPIO_SetPinInterruptConfig(BOARD_SW3_GPIO, BOARD_SW3_GPIO_PIN, kGPIO_InterruptFallingEdge);
    EnableIRQ(BOARD_SW3_IRQ);
    GPIO_PinInit(BOARD_SW3_GPIO, BOARD_SW3_GPIO_PIN, &sw_config);

    pwm_main();
    self_test();
    init_i3c_p3t1755();
    restore_alarm(&alarm_hour, &alarm_min);
    if ((current_local_time.hour > alarm_hour) 
        || ((current_local_time.hour == alarm_hour) && (current_local_time.minute > alarm_min)))
    {
        is_alarm_triggered = true;
    }
    SDK_DelayAtLeastUs(1e6, SDK_DEVICE_MAXIMUM_CPU_CLOCK_FREQUENCY);
    init_led();
    uint8_t  prev_second = 60;
    display_mode_t last_disp_mode = DISP_MAX;
    for (;;)
    {
        /*收到GPS数据，解析并判断闹钟*/
        analyze_gps_data();
        if (current_local_time.second != prev_second)
        {
            update_display();
            alarm_clock_check();
            read_temp();
            prev_second = current_local_time.second;
        }
        if ((last_disp_mode != current_disp_mode) || (digit_editing))    /*当前正在编辑闹钟，就要不停刷新LED,以实现字符快速闪烁*/
        {
            update_display(); 
            last_disp_mode = current_disp_mode;
        }
        /*LED状态刷新*/
        if (is_alarm_enabled)
        {
            LED_RED_OFF();
        }
        else
        {
            LED_RED_ON();
        }

        if (is_beeping)
        {
            uint32_t flag = cycle++ & 0x1FFFFF;
            if (flag == 0)
            {
                BEEP_ON();
            }
            else if (flag == 0x100000)
            {
                BEEP_OFF();
            }
        }
        else
        {
            BEEP_OFF();
        }

        if (digit_editing > 4)
        {
            save_alarm();
            digit_editing = 0;
        }
    }    /*for (;;)*/
}

static void save_alarm()
{
   if ((alarm_hour != alarm_hour_editing) || (alarm_min != alarm_min_editing))
   {
       alarm_hour = alarm_hour_editing;
       alarm_min = alarm_min_editing;
       uint8_t to_write[2 * sizeof(alarm_hour)];
       to_write[0] = alarm_hour;
       to_write[1] = alarm_min;
       Save_data_To_Flash(to_write, sizeof(to_write));
   }
}
