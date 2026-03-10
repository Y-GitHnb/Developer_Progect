#include "config.h"
#include "GPIO.h"
#include "UART.h"

/*************** IO config *****************/
void GPIO_config(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	GPIO_InitStructure.Pin = TX_GPIO_Pin | RX_GPIO_Pin; // GPIO_Pin_0 ~ GPIO_Pin_7
	GPIO_InitStructure.Mode = GPIO_PullUp;				// GPIO_PullUp, GPIO_HighZ, GPIO_OUT_OD, GPIO_OUT_PP
	GPIO_Inilize(GPIO_P3, &GPIO_InitStructure);

	GPIO_InitStructure.Pin = K1_GPIO_Pin | K2_GPIO_Pin;
	GPIO_InitStructure.Mode = GPIO_PullUp;
	GPIO_Inilize(GPIO_P3, &GPIO_InitStructure);
}

/*************** UART config *****************/
void UART_config(void)
{
	COMx_InitDefine COMx_InitStructure;				 // 结构定义
	COMx_InitStructure.UART_Mode = UART_8bit_BRTx;	 // 模式, UART_ShiftRight,UART_8bit_BRTx,UART_9bit,UART_9bit_BRTx
	COMx_InitStructure.UART_BRT_Use = BRT_Timer1;	 // 选择波特率发生器, BRT_Timer1,BRT_Timer2(串口2固定使用BRT_Timer2)
	COMx_InitStructure.UART_BaudRate = 115200ul;	 // 波特率, 一般 110 ~ 115200
	COMx_InitStructure.UART_RxEnable = ENABLE;		 // 接收允许, ENABLE或DISABLE
	COMx_InitStructure.BaudRateDouble = DISABLE;	 // 波特率加倍, ENABLE或DISABLE
	COMx_InitStructure.UART_Interrupt = ENABLE;		 // 中断允许, ENABLE或DISABLE
	COMx_InitStructure.UART_Priority = Priority_0;	 // 指定中断优先级(低到高) Priority_0,Priority_1,Priority_2,Priority_3
	COMx_InitStructure.UART_P_SW = UART1_SW_P30_P31; // 切换端口, UART1_SW_P30_P31,UART1_SW_P36_P37,UART1_SW_P16_P17,UART1_SW_P43_P44
	UART_Configuration(UART1, &COMx_InitStructure);	 // 初始化串口, UART1,UART2,UART3,UART4
}
