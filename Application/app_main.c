#include "cmsis_os2.h"
#include "main.h"
#include "string.h"

#define ADC_BUFFER_LEN  512
uint32_t adcDualBuffer[ADC_BUFFER_LEN];
uint32_t proccesBuffer[ADC_BUFFER_LEN / 2];
extern ADC_HandleTypeDef hadc1;
extern ADC_HandleTypeDef hadc2;
extern DMA_HandleTypeDef hdma_adc1;
extern UART_HandleTypeDef huart3;
uint16_t counter;
bool sample_ready = false;
/***********************************************************************/
/***********************************************************************/
/***********************************************************************/
void modbus_task(void *arg)
{
    (void)arg;
    Modbus_Init();

    eMB_AddReadOnlyReg(&counter, 0, 1);

    eMB_AddReadOnlyReg(&proccesBuffer[0], 1, 2);
    eMB_AddReadOnlyReg(&proccesBuffer[1], 3, 2);
    eMB_AddReadOnlyReg(&proccesBuffer[2], 5, 2);
    eMB_AddReadOnlyReg(&proccesBuffer[3], 7, 2);
    eMB_AddReadOnlyReg(&proccesBuffer[4], 9, 2);
    eMB_AddReadOnlyReg(&proccesBuffer[5], 11, 2);

    while(1)
    {
        osDelay(1);
        Ms_Tick_Modbus();
        Modbus_Procces();
    }
}
/***********************************************************************/
void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef* hadc) // çevrim süresi 128us
{
    if(sample_ready == false)
    {
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_RESET);
        // burasi ADC_BUFFER_LEN=512 için 2.5uS sürüyor
        for(int i = 0; i < ADC_BUFFER_LEN / 2; i++)
        {
            proccesBuffer[i] = adcDualBuffer[i];
        }
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_SET);
    }
    sample_ready = true;
}
/***********************************************************************/
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc) // çevrim süresi 128us
{
    // burasi ADC_BUFFER_LEN=512 için 2.5uS sürüyor
    if(sample_ready == false)
    {
        for(int j = 0, i = ADC_BUFFER_LEN / 2; i < ADC_BUFFER_LEN; i++)
        {
            proccesBuffer[j++] = adcDualBuffer[i];
        }
    }
    sample_ready = true;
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


    HAL_ADCEx_Calibration_Start(&hadc1, ADC_CALIB_OFFSET, ADC_SINGLE_ENDED);
    HAL_ADCEx_Calibration_Start(&hadc2, ADC_CALIB_OFFSET, ADC_SINGLE_ENDED);

    HAL_ADC_Start(&hadc2);
    HAL_ADCEx_MultiModeStart_DMA(&hadc1, (uint32_t*)adcDualBuffer, ADC_BUFFER_LEN * 2);

    osThreadNew(modbus_task, NULL, &modbus_task_attr);

    while(1)
    {
        counter++;

        HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_3);

        osDelay(1000);
        sample_ready = false;
    }
}
/***********************************************************************/
/***********************************************************************/
/***********************************************************************/