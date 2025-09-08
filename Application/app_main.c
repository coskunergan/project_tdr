#include "cmsis_os2.h"
#include "main.h"
#include "string.h"
#include "stdio.h"

#define ADC_BUFFER_LEN  512
uint32_t adcDualBuffer[ADC_BUFFER_LEN];
uint32_t proccesBuffer[ADC_BUFFER_LEN / 2];
extern ADC_HandleTypeDef hadc1;
extern ADC_HandleTypeDef hadc2;
extern DMA_HandleTypeDef hdma_adc1;
extern UART_HandleTypeDef huart3;

uint16_t counter;
bool sample_ready = false;

extern FDCAN_HandleTypeDef hfdcan1;
extern FDCAN_HandleTypeDef hfdcan2;
// FDCAN1 Defines
FDCAN_TxHeaderTypeDef   TxHeader1;
FDCAN_RxHeaderTypeDef   RxHeader1;
uint8_t               TxData1[12];
uint8_t               RxData1[12];


// FDCAN2 Defines
FDCAN_TxHeaderTypeDef   TxHeader2;
FDCAN_RxHeaderTypeDef   RxHeader2;
uint8_t               TxData2[12];
uint8_t               RxData2[12];
int indx = 0;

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
    eMB_AddReadOnlyReg(&RxData1[0], 7, 1);
    eMB_AddReadOnlyReg(&RxData1[2], 8, 1);
    eMB_AddReadOnlyReg(&RxData1[4], 9, 1);

    while(1)
    {
        osDelay(1);
        Ms_Tick_Modbus();
        Modbus_Procces();
    }
}
/***********************************************************************/
void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef* hadc) // çevrim süresi 102us
{
    if(sample_ready == false)
    {
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_RESET);
        // burasi ADC_BUFFER_LEN=512 için 3.5uS sürüyor
        for(int i = 0; i < ADC_BUFFER_LEN / 2; i++)
        {
            proccesBuffer[i] = adcDualBuffer[i];
        }
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_SET);
    }
    sample_ready = true;
}
/***********************************************************************/
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc) // çevrim süresi 102us
{
    // burasi ADC_BUFFER_LEN=512 için 3.5uS sürüyor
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
// FDCAN1 Callback
void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t RxFifo0ITs)
{
    if((RxFifo0ITs & FDCAN_IT_RX_FIFO0_NEW_MESSAGE) != RESET)
    {
        /* Retreive Rx messages from RX FIFO0 */
        if(HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO0, &RxHeader1, RxData1) != HAL_OK)
        {
            /* Reception Error */
            Error_Handler();
        }

        if(HAL_FDCAN_ActivateNotification(hfdcan, FDCAN_IT_RX_FIFO0_NEW_MESSAGE, 0) != HAL_OK)
        {
            /* Notification Error */
            Error_Handler();
        }
    }
}
/***********************************************************************/
// FDCAN2 Callback
void HAL_FDCAN_RxFifo1Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t RxFifo1ITs)
{
    if((RxFifo1ITs & FDCAN_IT_RX_FIFO1_NEW_MESSAGE) != RESET)
    {
        /* Retreive Rx messages from RX FIFO0 */
        if(HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO1, &RxHeader2, RxData2) != HAL_OK)
        {
            /* Reception Error */
            Error_Handler();
        }

        if(HAL_FDCAN_ActivateNotification(hfdcan, FDCAN_IT_RX_FIFO1_NEW_MESSAGE, 0) != HAL_OK)
        {
            /* Notification Error */
            Error_Handler();
        }

        sprintf((char *)TxData2, "FDCAN2TX %d", indx++);

        if(HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan2, &TxHeader2, TxData2) != HAL_OK)
        {
            Error_Handler();
        }
    }
}
/***********************************************************************/
void canbus_task(void *arg)
{
    FDCAN_FilterTypeDef sFilterConfig;

    sFilterConfig.IdType = FDCAN_STANDARD_ID;
    sFilterConfig.FilterIndex = 0;
    sFilterConfig.FilterType = FDCAN_FILTER_MASK;
    sFilterConfig.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
    sFilterConfig.FilterID1 = 0x22;
    sFilterConfig.FilterID2 = 0x22;
    sFilterConfig.RxBufferIndex = 0;
    if(HAL_FDCAN_ConfigFilter(&hfdcan1, &sFilterConfig) != HAL_OK)
    {
        /* Filter configuration Error */
        Error_Handler();
    }

    sFilterConfig.IdType = FDCAN_STANDARD_ID;
    sFilterConfig.FilterIndex = 0;
    sFilterConfig.FilterType = FDCAN_FILTER_MASK;
    sFilterConfig.FilterConfig = FDCAN_FILTER_TO_RXFIFO1;
    sFilterConfig.FilterID1 = 0x11;
    sFilterConfig.FilterID2 = 0x11;
    sFilterConfig.RxBufferIndex = 0;
    if(HAL_FDCAN_ConfigFilter(&hfdcan2, &sFilterConfig) != HAL_OK)
    {
        /* Filter configuration Error */
        Error_Handler();
    }

// STart FDCAN1
    if(HAL_FDCAN_Start(&hfdcan1) != HAL_OK)
    {
        Error_Handler();
    }

// STart FDCAN2
    if(HAL_FDCAN_Start(&hfdcan2) != HAL_OK)
    {
        Error_Handler();
    }

// Activate the notification for new data in FIFO0 for FDCAN1
    if(HAL_FDCAN_ActivateNotification(&hfdcan1, FDCAN_IT_RX_FIFO0_NEW_MESSAGE, 0) != HAL_OK)
    {
        /* Notification Error */
        Error_Handler();
    }


// Activate the notification for new data in FIFO1 for FDCAN2
    if(HAL_FDCAN_ActivateNotification(&hfdcan2, FDCAN_IT_RX_FIFO1_NEW_MESSAGE, 0) != HAL_OK)
    {
        /* Notification Error */
        Error_Handler();
    }

// Configure TX Header for FDCAN1
    TxHeader1.Identifier = 0x11;
    TxHeader1.IdType = FDCAN_STANDARD_ID;
    TxHeader1.TxFrameType = FDCAN_DATA_FRAME;
    TxHeader1.DataLength = FDCAN_DLC_BYTES_12;
    TxHeader1.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
    TxHeader1.BitRateSwitch = FDCAN_BRS_OFF;
    TxHeader1.FDFormat = FDCAN_FD_CAN;
    TxHeader1.TxEventFifoControl = FDCAN_NO_TX_EVENTS;
    TxHeader1.MessageMarker = 0;


// Configure TX Header for FDCAN2
    TxHeader2.Identifier = 0x22;
    TxHeader2.IdType = FDCAN_STANDARD_ID;
    TxHeader2.TxFrameType = FDCAN_DATA_FRAME;
    TxHeader2.DataLength = FDCAN_DLC_BYTES_12;
    TxHeader2.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
    TxHeader2.BitRateSwitch = FDCAN_BRS_OFF;
    TxHeader2.FDFormat = FDCAN_FD_CAN;
    TxHeader2.TxEventFifoControl = FDCAN_NO_TX_EVENTS;
    TxHeader2.MessageMarker = 0;

    while(1)
    {
        sprintf((char *)TxData1, "FDCAN1TX %d", indx++);

        if(HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan1, &TxHeader1, TxData1) != HAL_OK)
        {
            Error_Handler();
        }
        HAL_Delay(100);
    }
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

    const osThreadAttr_t canbus_task_attr =
    {
        .name = "CanBus_Task",
        .priority = osPriorityLow,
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

    osThreadNew(canbus_task, NULL, &canbus_task_attr);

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