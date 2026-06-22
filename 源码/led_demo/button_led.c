#include <stdio.h>
#include <stdlib.h>
#include <memory.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "iot_errno.h"

uint8_t led_status = 0; // 用于控制LED的状态，0表示LED关闭，1表示LED打开

#define LED_GPIO_NUM 9                         // 定义LED连接的GPIO引脚编号为9
#define LED_GPIO_DIR 1                         // 设定LED引脚为输出模式（1表示输出）
#define LED_GPIO_FUN HI_IO_FUNC_GPIO_9_GPIO    // 设置LED的GPIO功能为普通GPIO
#define BUTTON_GPIO_NUM 5                      // 定义按键连接的GPIO引脚编号为5
#define BUTTON_GPIO_DIR 0                      // 设定按钮引脚为输入模式（0表示输入）
#define BUTTON_GPIO_FUN HI_IO_FUNC_GPIO_5_GPIO // 设置按钮的GPIO功能为普通GPIO

// 初始化GPIO接口
static void gpio_init()
{
    // 初始化LED GPIO引脚
    IoTGpioInit(LED_GPIO_NUM);                          // 初始化GPIO9
    IoTGpioSetDir(LED_GPIO_NUM, LED_GPIO_DIR);          // 设置GPIO9为输出模式
    hi_io_set_func(LED_GPIO_NUM, LED_GPIO_FUN);         // 设置GPIO9为普通GPIO功能
    IoTGpioSetOutputVal(LED_GPIO_NUM, IOT_GPIO_VALUE1); // 设置LED初始为关闭状态

    // 初始化按钮GPIO引脚
    IoTGpioInit(BUTTON_GPIO_NUM);                     // 初始化GPIO5
    hi_io_set_func(BUTTON_GPIO_NUM, BUTTON_GPIO_FUN); // 设置GPIO5为普通GPIO功能
    IoTGpioSetDir(BUTTON_GPIO_NUM, BUTTON_GPIO_DIR);  // 设置GPIO5为输入模式
    hi_io_set_pull(BUTTON_GPIO_NUM, HI_IO_PULL_UP);   // 设置GPIO5为上拉输入模式
}

// 按钮中断回调函数
static void gpio5_isr_callback()
{
    // 每次中断发生时，切换LED状态（开关）
    led_status = !led_status;
}

// 按键中断监控函数
static void interrupt_monitor(void)
{
    unsigned int ret = 0;

    // 注册GPIO5的中断回调函数，触发方式为下降沿
    ret = IoTGpioRegisterIsrFunc(BUTTON_GPIO_NUM, IOT_INT_TYPE_EDGE, IOT_GPIO_EDGE_FALL_LEVEL_LOW, gpio5_isr_callback, NULL);
    if (ret == IOT_SUCCESS) // 如果注册成功，打印成功信息
    {
        printf(" register gpio5\r\n");
    }
}

// 控制LED状态的任务函数
static void Button_Led_Task(void)
{
    while (1)
    {
        if (led_status) // 如果LED状态为1，点亮LED
        {
            IoTGpioSetOutputVal(LED_GPIO_NUM, IOT_GPIO_VALUE0); // 点亮LED（GPIO9输出低电平）
        }
        else // 如果LED状态为0，关闭LED
        {
            IoTGpioSetOutputVal(LED_GPIO_NUM, IOT_GPIO_VALUE1); // 熄灭LED（GPIO9输出高电平）
        }
        osDelay(2); // 延时2ms，防止占用过多CPU时间
    }
}

// 主程序入口
static void MainEntry(void)
{
    gpio_init();         // 初始化GPIO接口
    interrupt_monitor(); // 注册按钮中断

    osThreadAttr_t attr;              // 任务属性结构体
    attr.name = "Button_Led_Task";    // 设置任务名称
    attr.attr_bits = 0U;              // 默认属性
    attr.cb_mem = NULL;               // 回调函数内存
    attr.cb_size = 0U;                // 回调函数内存大小
    attr.stack_mem = NULL;            // 任务栈内存
    attr.stack_size = 1024 * 4;       // 设置任务栈大小为4KB
    attr.priority = osPriorityNormal; // 设置任务优先级为正常

    // 创建一个新线程执行LED控制任务
    if (osThreadNew(Button_Led_Task, NULL, &attr) == NULL)
    {
        printf("[MAIN_Example] Falied to create Button_Led_Task!\n"); // 如果创建任务失败，打印错误信息
    }
    else
    {
        printf("[MAIN_Example] Success to create Button_Led_Task!\n"); // 如果创建任务成功，打印成功信息
    }
}

// 应用启动入口，执行MainEntry函数
APP_FEATURE_INIT(MainEntry);
