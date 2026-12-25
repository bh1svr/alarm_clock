#include "board.h"
#include "fsl_port.h"
#include "fsl_gpio.h"
#include "gps_parser.h"
#include "led.h"
#include <stdint.h>

#define uchar uint8_t
#define uint  uint32_t
#define GPCS   GPIO3
#define PINCS  1U
#define GPCLK  GPIO3
#define PINCLK 31U
#define GPDIN  GPIO1
#define PINDIN 14U
#define CS(x) GPIO_PinWrite(GPCS, PINCS, x);
#define CLK(x) GPIO_PinWrite(GPCLK, PINCLK, x);
#define DIN(x) GPIO_PinWrite(GPDIN, PINDIN, x);

static void Write_Max7219(uchar address,uchar dat);
static _Bool is_sleep = true;

void update_led(uint8_t *to_show)
{
    static uint8_t showing[LED_CNT] = {BLANK, BLANK, BLANK, BLANK, BLANK, BLANK, BLANK, BLANK};

    for (uint8_t i = 0; i < LED_CNT; i++)
    {
        if (to_show[i] != showing[i])
        {
            Write_Max7219(8 - i, to_show[i]);
            showing[i] = to_show[i];
        }
    }
}

void enable_led()
{
    if (is_sleep)
    {
        Write_Max7219(0x0c, 0x01);       //掉电模式：0，普通模式：1
        is_sleep = false;
    }
}

void disable_led()
{
    if (!is_sleep)
    {
        Write_Max7219(0x0c, 0x00);       //掉电模式：0，普通模式：1
        is_sleep = true;
    }
}

static void init_pins_3colorsLED()
{
    gpio_pin_config_t gpio3_pin63_config = {
        .pinDirection = kGPIO_DigitalOutput,
        .outputLogic = 0U
    };
    /* Initialize GPIO functionality on pin PIO3_12 (pin 63)  */
    GPIO_PinInit(GPIO3, 12U, &gpio3_pin63_config);

    const port_pin_config_t port3_12_pin63_config = {/* Internal pull-up/down resistor is disabled */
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
                                                     /* Pin is configured as P3_12 */
                                                     kPORT_MuxAlt0,
                                                     /* Digital input enabled */
                                                     kPORT_InputBufferEnable,
                                                     /* Digital input is not inverted */
                                                     kPORT_InputNormal,
                                                     /* Pin Control Register fields [15:0] are not locked */
                                                     kPORT_UnlockRegister};
    /* PORT3_12 (pin 63) is configured as P3_12 */
    PORT_SetPinConfig(PORT3, 12U, &port3_12_pin63_config);
}

static void init_pins_led()
{
        gpio_pin_config_t gpio_led_config = {
        .pinDirection = kGPIO_DigitalOutput,
        .outputLogic = 0U
    };
    /* Initialize GPIO functionality on pin PIO3_12 (pin 63)  */
    GPIO_PinInit(GPIO3,  1U, &gpio_led_config);
    GPIO_PinInit(GPIO3, 31U, &gpio_led_config);
    GPIO_PinInit(GPIO1, 14U, &gpio_led_config);

    const port_pin_config_t port_led_config = {/* Internal pull-up/down resistor is disabled */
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
                                                     kPORT_MuxAlt0,
                                                     /* Digital input enabled */
                                                     kPORT_InputBufferEnable,
                                                     /* Digital input is not inverted */
                                                     kPORT_InputNormal,
                                                     /* Pin Control Register fields [15:0] are not locked */
                                                     kPORT_UnlockRegister};
    PORT_SetPinConfig(PORT3,  1U, &port_led_config);
    PORT_SetPinConfig(PORT3, 31U, &port_led_config);
    PORT_SetPinConfig(PORT1, 14U, &port_led_config);
}

//--------------------------------------------

//功能：向MAX7219(U3)写入字节

//入口参数：DATA 

//出口参数：无

//说明：

void Write_Max7219_byte(uchar DATA)         
{
    	uchar i;    
        CS(0);

	    for(i=8;i>=1;i--)
        {		  
            CLK(0); 
            if (DATA&0x80)
            {
                DIN(1);
            }
            else
            {
                DIN(0);
            }
            DATA=DATA<<1;
            CLK(1);
        }                                 
}

//-------------------------------------------

//功能：向MAX7219写入数据

//入口参数：address、dat

//出口参数：无

//说明：

static void Write_Max7219(uchar address,uchar dat)
{ 
     CS(0);
	 Write_Max7219_byte(address);           //写入地址，即数码管编号

     Write_Max7219_byte(dat);               //写入数据，即数码管显示数字 
     CS(1);
}

void Init_MAX7219(void)
{

 Write_Max7219(0x09, 0xff);       //译码方式：BCD码

 Write_Max7219(0x0a, 0x03);       //亮度

 Write_Max7219(0x0b, 0x07);       //扫描界限；4个数码管显示
}

void init_led(void)
{
    init_pins_3colorsLED();
    init_pins_led();
    Init_MAX7219();
    Write_Max7219(0x0f, 0x00);       //显示测试：1；测试结束，正常显示：0
    for (uint8_t i = 1; i <= LED_CNT; i++)
    {
        Write_Max7219(i, BLANK);
    }
}


