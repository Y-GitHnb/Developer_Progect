#include "LED_circle.h"

/*
CLR    PB4
RCLK   PB5 //上升沿并行输出
SRCLK  PB6 //上升沿移位
SER1   PB7

*/
//CLR_Pin|RCLK_Pin|SRCLK_Pin|SER1_Pin


//全局变量便于DEBUG

uint8_t LED_sequence = 0;//应当点亮的LED序号
uint32_t LED_Circle_DATA_LAST = 0;//记录上一次的数据
uint32_t LED_Circle_DATA  = 0;//LED控制参数
uint32_t LED_Circle_DATA_TEMP = 0;//
uint8_t LED_sequence_opposite = 0;//用于存放要点的灯的正对面的灯的序号


extern uint8_t send_string[32];//用于串口打印



//复位一次输出
void HC595_CLR(void)
{
	HAL_GPIO_WritePin(GPIOB, CLR_Pin, 0);//CLR引脚产生一次低电平
	__NOP();
	HAL_GPIO_WritePin(GPIOB, CLR_Pin, 1);
	
	HAL_GPIO_WritePin(GPIOB, SER1_Pin, 0);//串行数据引脚置零
	HAL_GPIO_WritePin(GPIOB, SRCLK_Pin, 0);//移位信号置零
	HAL_GPIO_WritePin(GPIOB, RCLK_Pin, 0);//并行输出信号置零

}

//HC595组合的移位，times为移位次数
void HC595_Bit_Shift(uint8_t times)	
{
	while(times --){
		HAL_GPIO_WritePin(GPIOB, SRCLK_Pin, 1);//产生一个上升沿，移位1次
		__NOP();//保持一定时间的高电平
		HAL_GPIO_WritePin(GPIOB, SRCLK_Pin, 0);
	
	}
}

//HC595进行一次并行输出
void HC595_Parallel_Out(void)	
{
	HAL_GPIO_WritePin(GPIOB, RCLK_Pin, 0);
	__NOP();
	HAL_GPIO_WritePin(GPIOB, RCLK_Pin, 1);
}


//对第一片595的SER引脚进行操作
void HC595_SER(uint8_t SER_OR_RESET)
{
	HAL_GPIO_WritePin(GPIOB, SER1_Pin, SER_OR_RESET);
	__NOP();
}

//点亮特定序号的灯，以最底下的LED为序号1
void LED_Circle_Specific_ones(uint32_t control_data)
{
	uint8_t bit_cnt = 0;//读取32位LED circle数据时的计数
	
	HC595_CLR();//复位一次
	

	for(bit_cnt = 32; bit_cnt > 0; bit_cnt--){//移位寄存器应当先移入高位数据，所以从第32位移入
		if(control_data & (1 << (bit_cnt - 1)))//判断此位0/1
			HC595_SER(1);
		else
			HC595_SER(0);
		
		HC595_Bit_Shift(1);//每次判断完一位后，移位一次
	}
	
	HC595_Parallel_Out();//并行输出
	

}

//角度转化为32位DATA
void LED_Circle_Degree_to_DATA(uint16_t degree)
{
	LED_Circle_DATA = 0;
	
	LED_sequence = (uint8_t)(degree/11.25 + 0.5) + 1;//计算第几个灯亮，并且四舍五入
	
	if(LED_sequence == 33)
		LED_sequence = 1;
	
	LED_Circle_DATA |= 1 << (LED_sequence - 1);//赋值

}	


//32个灯: 360°，以最底下的LED1为0°，LED1: 0°, LED2: 11.25°， LEDx: 11.25(x - 1).
//4个移位寄存器，对应4个8位数据，故总共为一个32 bits/4 bytes 数据
//degree为角度值，0-359°
void LED_Circle_Specific_Degree(uint16_t degree)
{
	
	LED_Circle_Degree_to_DATA(degree);
	
	LED_Circle_Specific_ones(LED_Circle_DATA);//按控制参数点灯
	
	LED_Circle_DATA_LAST = LED_Circle_DATA;

}

//0-360°流水灯
void LED_Circle_Flow(void)
{
	uint16_t flow_degree = 0;
	
	while(flow_degree < 360){
		flow_degree++;
		LED_Circle_Specific_Degree(flow_degree);//点亮特定角度的灯
		HAL_Delay(0);
	}
}

//一个一个全部点亮
void LED_Circle_All_On_Slow(void)	
{
	LED_Circle_DATA = 0;
	
	for(uint8_t i = 0; i < 32; i++){
		LED_Circle_DATA |= 1 << i;
		LED_Circle_Specific_ones(LED_Circle_DATA);//按控制参数点灯
		HAL_Delay(10);
	}


}

//直接全部点亮
void LED_Circle_All_On_Fast(void)	
{
	LED_Circle_DATA = 0xffffffff;
	LED_Circle_Specific_ones(LED_Circle_DATA);//按控制参数点灯
	LED_Circle_DATA_LAST = LED_Circle_DATA;

}

//直接全部关掉
void LED_Circle_All_Off_Fast()	
{
	LED_Circle_DATA = 0;
	LED_Circle_Specific_ones(LED_Circle_DATA);//按控制参数点灯
	
	
}

//外环到内环全亮时的顺滑点亮
void LED_Circle_All_On_Smooth(uint32_t Initial_DATA)
{
	LED_Circle_DATA = Initial_DATA;
	
	
	for(uint8_t i = 1; i < 17;i++){//点16次，多最后一次把对面的灯点亮
		if((Initial_DATA << i) != 0)//还未越过1/32交界处
			LED_Circle_DATA |= Initial_DATA << i;//逆时针点亮一位
		else//越过了
			LED_Circle_DATA |= Initial_DATA >> (32 - i);//越过1/32交界处，逆时针点亮一位
		
		if((Initial_DATA >> i) != 0)//还未越过1/32交界处
			LED_Circle_DATA |= Initial_DATA >> i;//顺时针
		else
			LED_Circle_DATA |= Initial_DATA << (32 - i);//越过1/32交界处，顺时针
	
		
		
		
		
		LED_Circle_Specific_ones(LED_Circle_DATA);//按控制参数点灯
		HAL_Delay(10);
	}
	
	LED_Circle_DATA_LAST = 0xffffffff;//记录上次是全部点亮
	
}



//内环全亮到外环单亮时的顺滑点亮
void LED_Circle_All_Off_Smooth_Degree(uint16_t Final_Degree)
{
	LED_Circle_Degree_to_DATA(Final_Degree);//角度转化为32位DATA
	
	LED_Circle_DATA_TEMP = LED_Circle_DATA;//记录DATA
		
	
	
	LED_sequence_opposite = LED_sequence + 16;//求对面的序号
	if(LED_sequence_opposite > 32)
		LED_sequence_opposite -= 32;
	
	LED_Circle_DATA_TEMP = 0xffffffff;//从全亮的状态开始，后面开始关灯
	
//	sprintf((char *)send_string, "S_i: %d, LED_sequence_opposite: %d\r\n", S_i,LED_sequence_opposite);	
//	HAL_UART_Transmit_DMA(&huart1, send_string, strlen(send_string));
	
	LED_Circle_DATA_TEMP &= ~(1 << (LED_sequence_opposite - 1));//先关掉正对面的灯

	
	for(uint8_t i = 1; i < 16;i++){
		//逆时针点亮
		if(LED_sequence_opposite + i <= 32){//没有越过1/32分界线
			LED_Circle_DATA_TEMP &= ~(1 << (LED_sequence_opposite - 1 + i));//逆时针置那一位为0
			
		}
		else{//越过1/32分界线
			LED_Circle_DATA_TEMP &= ~(1 << (LED_sequence_opposite - 1 + i - 32));//逆时针置那一位为0
		}
		
		//顺时针点亮
		if((LED_sequence_opposite - i) > 0)//没有越过1/32分界线
			LED_Circle_DATA_TEMP &= ~(1 << (LED_sequence_opposite - 1 - i));//顺时针置那一位为0
		else//越过
			LED_Circle_DATA_TEMP &= ~(1 << (LED_sequence_opposite - 1 - i + 32));//顺时针置那一位为0
		
		LED_Circle_Specific_ones(LED_Circle_DATA_TEMP);//按控制参数点灯
		HAL_Delay(10);
	}
	

	
	LED_Circle_DATA_LAST = LED_Circle_DATA;
	
}



