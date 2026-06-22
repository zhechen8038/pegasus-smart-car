#include <stdio.h>
#include <stdlib.h>
#include <memory.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "hi_time.h"
#include "robot_control.h"
#include "hi_adc.h"
#include "iot_errno.h"

#define GPIO5 5
#define FUNC_GPIO 0
#define ADC_TEST_LENGTH (20)
#define VLT_MIN (100)

unsigned short g_gpio5_adc_buf[ADC_TEST_LENGTH] = {0};
unsigned int g_gpio5_tick = 0;
unsigned char g_car_status = CAR_STOP_STATUS;

extern void car_backward(void);
extern void car_forward(void);
extern void car_left(void);
extern void car_right(void);
extern void car_stop(void);
extern void engine_turn_left(void);
extern void engine_turn_right(void);
extern void regress_middle(void);

void switch_init(void)
{
    IoTGpioInit(5);
    hi_io_set_func(5, 0);
    IoTGpioSetDir(5, IOT_GPIO_DIR_IN);
    hi_io_set_pull(5, 1);
}

// 按键中断响应函数
void gpio5_isr_func_mode(void)
{
    printf("gpio5_isr_func_mode start\n");
    unsigned int tick_interval = 0;
    unsigned int current_gpio5_tick = 0;

    current_gpio5_tick = hi_get_tick();
    tick_interval = current_gpio5_tick - g_gpio5_tick;

    if (tick_interval < KEY_INTERRUPT_PROTECT_TIME)
    {
        return NULL;
    }
    g_gpio5_tick = current_gpio5_tick;

    if (g_car_status == CAR_STOP_STATUS)
    {
        g_car_status = CAR_TRACE_STATUS; // 寻迹
        printf("trace\n");
    }
    else if (g_car_status == CAR_TRACE_STATUS)
    {
        g_car_status = CAR_OBSTACLE_AVOIDANCE_STATUS; // 超声波
        printf("ultrasonic\n");
    }
    else if (g_car_status == CAR_OBSTACLE_AVOIDANCE_STATUS)
    {
        g_car_status = CAR_STOP_STATUS; // 停止
        printf("stop\n");
    }
}

unsigned char get_gpio5_voltage(void *param)
{
    int i;
    unsigned short data;
    unsigned int ret;
    unsigned short vlt;
    float voltage;
    float vlt_max = 0;
    float vlt_min = VLT_MIN;

    hi_unref_param(param);
    memset_s(g_gpio5_adc_buf, sizeof(g_gpio5_adc_buf), 0x0, sizeof(g_gpio5_adc_buf));
    for (i = 0; i < ADC_TEST_LENGTH; i++)
    {
        ret = hi_adc_read(HI_ADC_CHANNEL_2, &data, HI_ADC_EQU_MODEL_4, HI_ADC_CUR_BAIS_DEFAULT, 0xF0);
        // ADC_Channal_2  自动识别模式  CNcomment:4次平均算法模式 CNend */
        if (ret != IOT_SUCCESS)
        {
            printf("ADC Read Fail\n");
            return NULL;
        }
        g_gpio5_adc_buf[i] = data;
    }

    for (i = 0; i < ADC_TEST_LENGTH; i++)
    {
        vlt = g_gpio5_adc_buf[i];
        voltage = (float)vlt * 1.8 * 4 / 4096.0;
        /* vlt * 1.8* 4 / 4096.0为将码字转换为电压 */
        vlt_max = (voltage > vlt_max) ? voltage : vlt_max;
        vlt_min = (voltage < vlt_min) ? voltage : vlt_min;
    }
    printf("vlt_max is %f\r\n", vlt_max);
    if (vlt_max > 0.6 && vlt_max < 1.0)
    {
        gpio5_isr_func_mode();
    }
}

// 按键中断
void interrupt_monitor(void)
{
    unsigned int ret = 0;
    /*gpio5 switch2 mode*/
    g_gpio5_tick = hi_get_tick();
    ret = IoTGpioRegisterIsrFunc(GPIO5, IOT_INT_TYPE_EDGE, IOT_GPIO_EDGE_FALL_LEVEL_LOW, get_gpio5_voltage, NULL);
    if (ret == IOT_SUCCESS)
    {
        printf(" register gpio5\r\n");
    }
}

void *RobotCarTestTask(void *param)
{
    printf("switch\r\n");
    switch_init();
    interrupt_monitor();

    while (1)
    {
        switch (g_car_status)
        {
        case CAR_STOP_STATUS:
            car_stop();
            break;
        case CAR_OBSTACLE_AVOIDANCE_STATUS:
        //预留避障模式
            break;
        case CAR_TRACE_STATUS:
        //预留循迹模式
            break;
        default:
            break;
        }
        IoTWatchDogDisable();
        osDelay(20);
    }
}
void RobotCarDemo(void)
{
    osThreadAttr_t attr;

    attr.name = "RobotCarTestTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 10240;
    attr.priority = 25;

    if (osThreadNew(RobotCarTestTask, NULL, &attr) == NULL)
    {
        printf("[Ssd1306TestDemo] Falied to create RobotCarTestTask!\n");
    }
}
APP_FEATURE_INIT(RobotCarDemo);