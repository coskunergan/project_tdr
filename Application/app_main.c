#include "cmsis_os2.h"
#include "main.h"
#include "string.h"

#define ADC_BUFFER_LEN  512
uint32_t adcDualBuffer[ADC_BUFFER_LEN];
extern ADC_HandleTypeDef hadc1;
extern UART_HandleTypeDef huart3;
uint16_t counter;
/***********************************************************************/
/***********************************************************************/
/***********************************************************************/
void modbus_task(void *arg)
{
    (void)arg;
    Modbus_Init();

    eMB_AddReadOnlyReg(&counter, 0, 1);

    while(1)
    {
        osDelay(1);
        Ms_Tick_Modbus();
        Modbus_Procces();
    }
}
/***********************************************************************/
void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef* hadc)
{
    // ?rnek:
    // for (int i = 0; i < ADC_BUFFER_LEN / 2; i++) {
    //     islenen_veri_tamponu[i] = adcDualBuffer[i];
    // }
}
/***********************************************************************/
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc)
{
    // ?rnek:
    // for (int i = ADC_BUFFER_LEN / 2; i < ADC_BUFFER_LEN; i++) {
    //     islenen_veri_tamponu[i] = adcDualBuffer[i];
    // }
}
/***********************************************************************/
void app_main(void const* arg)
{
    (void)arg;

    const osThreadAttr_t modbus_task_attr =
    {
        .name = "ModBus_Task",
        //.priority = osPriorityHigh,
        //.priority = osPriorityNormal,
        //.priority = osPriorityLow,
        .priority = osPriorityIdle,
    };

    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOC_CLK_ENABLE();
    GPIO_InitStruct.Pin = GPIO_PIN_2 | GPIO_PIN_3; // LED green = GPIO_PIN_3 , LED red = GPIO_PIN_2
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    HAL_ADCEx_MultiModeStart_DMA(&hadc1, (uint32_t*)adcDualBuffer, ADC_BUFFER_LEN);

    osThreadNew(modbus_task, NULL, &modbus_task_attr);

    //char msg[] = "Merhaba Dunya\r\n";
    //HAL_UART_Transmit(&huart3, (uint8_t*)msg, strlen(msg), HAL_MAX_DELAY);
    //HAL_UART_Transmit_IT(&huart3, (uint8_t*)msg, strlen(msg));

    while(1)
    {
        counter++;

        HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_3);

        osDelay(50);

        //HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_RESET);

        //osDelay(50);
    }
}
/***********************************************************************/
/***********************************************************************/
/***********************************************************************/