/*
*  Modbus Library
*
*  Created on: Oct 30, 2019
*
*  Author: Coskun ERGAN
*/

#include CMSIS_device_header
#include "main.h"
#include "lib_modbus.h"

#include "modbus\include\mb.h"
#include "modbus\include\mbport.h"

#define PRINT_UART_TX_BUFFER_SIZE        128

uint8_t rx_byte;
uint8_t usart_tx_buffer[PRINT_UART_TX_BUFFER_SIZE];
uint8_t usart_tx_counter;
uint8_t usart_tx_index;
extern UART_HandleTypeDef huart3;
/*********************************************************/
void Modbus_Hw_SendByte(uint8_t byte)
{
    if(usart_tx_index == usart_tx_counter)
    {
        usart_tx_buffer[usart_tx_index++] = byte;
        HAL_UART_Transmit_IT(&huart3, &usart_tx_buffer[usart_tx_counter++], 1);
    }
    else
    {
        usart_tx_buffer[usart_tx_index++] = byte;
    }
    if(usart_tx_index == PRINT_UART_TX_BUFFER_SIZE)
    {
        usart_tx_index = 0;
    }
}
/*********************************************************/
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    if(huart->Instance == USART3)
    {
        if(usart_tx_index != usart_tx_counter)
        {
            HAL_UART_Transmit_IT(huart, &usart_tx_buffer[usart_tx_counter++], 1);
            if(usart_tx_counter >= PRINT_UART_TX_BUFFER_SIZE)
            {
                usart_tx_counter = 0;
            }
        }
        else
        {
            pxMBFrameCBTransmitterEmpty();
        }
    }
}
/*********************************************************/
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if(huart->Instance == USART3)
    {
        pxMBFrameCBByteReceived();
        HAL_UART_Receive_IT(huart, &rx_byte, 1);
    }
}
/*********************************************************/
uint8_t Modbus_Hw_GetByte(void)
{
    return rx_byte;
}
/*********************************************************/
void Modbus_Hw_Init(uint8_t port, uint32_t baudrate, uint8_t databit, uint8_t parity)
{
    // settings in to uart_print_init.
}
/*********************************************************/
void Modbus_Hw_Rx_State(uint8_t state)
{
    if(state == MB_TRUE)
    {
        HAL_UART_Receive_IT(&huart3, &rx_byte, 1);
    }
    else
    {
    }
}
/*********************************************************/
void Modbus_Hw_Tx_State(uint8_t state)
{
    if(state == MB_TRUE)
    {
        pxMBFrameCBTransmitterEmpty();
    }
    else
    {
    }
}
/*********************************************************/
void Modbus_Hw_Disable(void)
{
    __NOP();
}
/*********************************************************/
/*********************************************************/
/*********************************************************/

