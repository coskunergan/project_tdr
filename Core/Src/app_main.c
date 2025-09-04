#include "cmsis_os2.h"
#include "main.h"

void test_task(void *arg)
{
    (void)arg;

    while(1)
    {

        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_SET);

        osDelay(500);

        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_RESET);

        osDelay(500);
    }
}

void app_main(void const* arg)
{
    (void)arg;

    // Görev parametrelerini tanimla
//    const osThreadAttr_t task_attr =
//    {
//        .name = "TEST_Task"
//    };

//    GPIO_InitTypeDef GPIO_InitStruct = {0};

//    __HAL_RCC_GPIOC_CLK_ENABLE();
//    GPIO_InitStruct.Pin = GPIO_PIN_2;
//    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
//    GPIO_InitStruct.Pull = GPIO_NOPULL;
//    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
//    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
//
//
//    osThreadId_t led_task_id = osThreadNew(test_task, NULL, &task_attr);

    while(1)
    {
        // Hata durumunda ne yapilacagini buraya yazabilirsiniz
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_SET);

        osDelay(500);

        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_RESET);

        osDelay(500);
    }

}