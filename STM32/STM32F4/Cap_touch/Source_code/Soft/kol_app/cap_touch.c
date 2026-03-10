#include "cap_touch.h"

/*
RIGHT   A6  TIM3CH1
UP      A7  TIM3CH2
DOWN    B0  TIM3CH3
LEFT    B1  TIM3CH4
CENTER  B10 TIM2CH3
*/


/******************** TPAD 引脚配置参数定义 **************************/
//时钟1
#define TOUCHPAD_TIM_1st                             &htim3
#define TOUCHPAD_TIM_RCC_TIM_1st_CLK_ENABLE()        __HAL_RCC_TIM3_CLK_ENABLE()
#define TOUCHPAD_TIM_RCC_TIM_1st_CLK_DISABLE()       __HAL_RCC_TIM3_CLK_DISABLE()

#define TOUCHPAD_TIM_1st_CHANNEL_1st                 TIM_CHANNEL_1
#define TOUCHPAD_TIM_1st_FLAG_CCR_1st               TIM_FLAG_CC1

#define TOUCHPAD_TIM_1st_CHANNEL_2st                 TIM_CHANNEL_2
#define TOUCHPAD_TIM_1st_FLAG_CCR_2st                TIM_FLAG_CC2

#define TOUCHPAD_TIM_1st_CHANNEL_3st                 TIM_CHANNEL_3
#define TOUCHPAD_TIM_1st_FLAG_CCR_3st                TIM_FLAG_CC3

#define TOUCHPAD_TIM_1st_CHANNEL_4st                 TIM_CHANNEL_4
#define TOUCHPAD_TIM_1st_FLAG_CCR_4st                TIM_FLAG_CC4

//时钟2
#define TOUCHPAD_TIM_2nd                             &htim2
#define TOUCHPAD_TIM_RCC_TIM_2nd_CLK_ENABLE()        __HAL_RCC_TIM2_CLK_ENABLE()
#define TOUCHPAD_TIM_RCC_TIM_2nd_CLK_DISABLE()       __HAL_RCC_TIM2_CLK_DISABLE()

#define TOUCHPAD_TIM_2nd_CHANNEL_1st                 TIM_CHANNEL_3
#define TOUCHPAD_TIM_2nd_FLAG_CCR_1st                TIM_FLAG_CC3

//GPIOA
#define TOUCHPAD_GPIO_RCC_GPIO_1st_CLK_ENABLE()       __HAL_RCC_GPIOA_CLK_ENABLE()
#define TOUCHPAD_GPIO_1st_PIN                   		 GPIO_PIN_6|GPIO_PIN_7
#define TOUCHPAD_GPIO_1st                        		 GPIOA

//GPIOB
#define TOUCHPAD_GPIO_RCC_GPIO_2nd_CLK_ENABLE()       __HAL_RCC_GPIOB_CLK_ENABLE()
#define TOUCHPAD_GPIO_2nd_PIN                    		 GPIO_PIN_0|GPIO_PIN_1
#define TOUCHPAD_GPIO_2nd                        		 GPIOB

//GPIOB2
#define TOUCHPAD_GPIO_2nd_PIN2                    		 GPIO_PIN_10



//定时器最大计数值
#define TPAD_ARR_MAX_VAL 	60000
//保存没按下时定时器计数值
__IO uint16_t tpad_default_val = 0;

extern uint8_t send_string[32];
extern uint32_t LED_Circle_DATA;//LED控制参数

uint16_t TIM_CAP_VALUE_BUFF[50] = {0};//用于计算默认值的buff
uint32_t TIM_CAP_VALUE_DEFAULT[5] = {0};//存放默认值的buff
uint16_t TIM_CAP_VALUE_NOW[5] = {0};//存放当前感知的捕获值
uint16_t TIM_CAP_VALUE_MAX[5] = {0};//存放多次感知后的最大捕获值
uint8_t release_cnt[5] = {0};//松开计数变量，单按模式下，按下一次后则计数变量置零，当松开后循环3次后才能再次认为有效按下
uint8_t Is_pressed[5] = {0};//按键按下指示数组 0-RIGHT, 1-UP, 2-DOWN, 3-LEFT, 4-CENTER

//以下参数用于角度计算
int16_t TIM_CAP_VALUE_NOW_delta[5] = {0};//存放计算的当前值与默认值的偏差
//0-RIGHT, 1-UP, 2-DOWN, 3-LEFT, 4-CENTER

struct TOUCH_STRUCT{
	uint16_t UP_DELTA;//比默认值的偏移值
	uint16_t RIGHT_DELTA;
	uint16_t DOWN_DELTA;
	uint16_t LEFT_DELTA;
	uint16_t CENTER_DELTA;
	
	float TOUCH_DEGREE;//计算触摸的角度
	
} TOUCH_DATA;

uint8_t quadrant = 0;

extern uint8_t T3_CH1_IC_IT_FLAG;
extern uint8_t T3_CH2_IC_IT_FLAG;
extern uint8_t T3_CH3_IC_IT_FLAG;
extern uint8_t T3_CH4_IC_IT_FLAG;
extern uint8_t T2_CH3_IC_IT_FLAG;

extern uint16_t t3_ic_it_cnt;

extern uint32_t LED_Circle_DATA_LAST;//记录上一次的数据


/****************************************
 *
 * 为电容按键放电
 * 清除定时器标志及计数
 *
 *****************************************/
static void TPAD_Reset(void)
{
  /* 定义IO硬件初始化结构体变量 */
  GPIO_InitTypeDef GPIO_InitStruct2,GPIO_InitStruct3, GPIO_InitStruct4;
	
  /* 使能电容按键引脚对应IO端口时钟 */  
  TOUCHPAD_GPIO_RCC_GPIO_1st_CLK_ENABLE();
	TOUCHPAD_GPIO_RCC_GPIO_2nd_CLK_ENABLE();
	
	//初始化为推挽输出（放电）
  HAL_GPIO_WritePin(TOUCHPAD_GPIO_1st, TOUCHPAD_GPIO_1st_PIN, GPIO_PIN_RESET);  //输出0,放电 
  GPIO_InitStruct2.Pin = TOUCHPAD_GPIO_1st_PIN;//IO pin编号
  GPIO_InitStruct2.Mode = GPIO_MODE_OUTPUT_PP;//输出推挽模式
	GPIO_InitStruct2.Pull = GPIO_NOPULL;
  GPIO_InitStruct2.Speed = GPIO_SPEED_FREQ_HIGH;//设置操作速度
	HAL_GPIO_Init(TOUCHPAD_GPIO_1st, &GPIO_InitStruct2);//初始化输出
	
	HAL_GPIO_WritePin(TOUCHPAD_GPIO_2nd, TOUCHPAD_GPIO_2nd_PIN|TOUCHPAD_GPIO_2nd_PIN2, GPIO_PIN_RESET);  //输出0,放电 
  GPIO_InitStruct3.Pin = TOUCHPAD_GPIO_2nd_PIN|TOUCHPAD_GPIO_2nd_PIN2;
  GPIO_InitStruct3.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct3.Pull = GPIO_NOPULL;
  GPIO_InitStruct3.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(TOUCHPAD_GPIO_2nd, &GPIO_InitStruct3);

  HAL_Delay(0);//1ms延时等待放电

	//初始化为输入捕获模式（浮空输入，充电）
	GPIO_InitStruct2.Pin = TOUCHPAD_GPIO_1st_PIN;
	GPIO_InitStruct2.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStruct2.Pull = GPIO_NOPULL;
	GPIO_InitStruct2.Speed = GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct2.Alternate = GPIO_AF2_TIM3;
	
	GPIO_InitStruct3.Pin = TOUCHPAD_GPIO_2nd_PIN;
	GPIO_InitStruct3.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStruct3.Pull = GPIO_NOPULL;
	GPIO_InitStruct3.Speed = GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct3.Alternate = GPIO_AF2_TIM3;
	
	
	GPIO_InitStruct4.Pin = TOUCHPAD_GPIO_2nd_PIN2;
	GPIO_InitStruct4.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStruct4.Pull = GPIO_NOPULL;
	GPIO_InitStruct4.Speed = GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct4.Alternate = GPIO_AF1_TIM2;

	T3_CH1_IC_IT_FLAG = 0;//输入捕获中断标志位置零
	T3_CH2_IC_IT_FLAG = 0;//输入捕获中断标志位置零
	T3_CH3_IC_IT_FLAG = 0;//输入捕获中断标志位置零
	T3_CH4_IC_IT_FLAG = 0;//输入捕获中断标志位置零
	T2_CH3_IC_IT_FLAG = 0;//输入捕获中断标志位置零
	
	__HAL_TIM_SET_COUNTER(TOUCHPAD_TIM_1st,0);// 清零定时器计数
	__HAL_TIM_SET_COUNTER(TOUCHPAD_TIM_2nd,0);// 清零定时器计数
	
  HAL_TIM_IC_Start_IT(TOUCHPAD_TIM_1st,TOUCHPAD_TIM_1st_CHANNEL_1st);//开启时钟1的输入捕获
	HAL_TIM_IC_Start_IT(TOUCHPAD_TIM_1st,TOUCHPAD_TIM_1st_CHANNEL_2st);
	HAL_TIM_IC_Start_IT(TOUCHPAD_TIM_1st,TOUCHPAD_TIM_1st_CHANNEL_3st);
	HAL_TIM_IC_Start_IT(TOUCHPAD_TIM_1st,TOUCHPAD_TIM_1st_CHANNEL_4st);
	HAL_TIM_IC_Start_IT(TOUCHPAD_TIM_2nd,TOUCHPAD_TIM_2nd_CHANNEL_1st);

	HAL_GPIO_Init(TOUCHPAD_GPIO_1st, &GPIO_InitStruct2);//设置GPIO为输入
	HAL_GPIO_Init(TOUCHPAD_GPIO_2nd, &GPIO_InitStruct3);
	HAL_GPIO_Init(TOUCHPAD_GPIO_2nd, &GPIO_InitStruct4);
}

/****************************************************
 *
 * 得到定时器捕获值
 * 如果超时,则直接返回定时器的计数值.
 *
 *****************************************************/
void TPAD_Get_Val(uint16_t *value1, uint16_t *value2, uint16_t *value3, uint16_t *value4, uint16_t *value5)
{		
	
  TPAD_Reset();//先进行放电和充电操作
	
	while(T3_CH1_IC_IT_FLAG  == 0) HAL_Delay(0);//等待进入IC中断，即等待上升沿
	*value1 = (uint16_t)HAL_TIM_ReadCapturedValue(TOUCHPAD_TIM_1st,TOUCHPAD_TIM_1st_CHANNEL_1st);
	
	while(T3_CH2_IC_IT_FLAG  == 0) HAL_Delay(0);//等待进入IC中断，即等待上升沿
	*value2 = (uint16_t)HAL_TIM_ReadCapturedValue(TOUCHPAD_TIM_1st,TOUCHPAD_TIM_1st_CHANNEL_2st);
	
	while(T3_CH3_IC_IT_FLAG  == 0) HAL_Delay(0);//等待进入IC中断，即等待上升沿
	*value3 = (uint16_t)HAL_TIM_ReadCapturedValue(TOUCHPAD_TIM_1st,TOUCHPAD_TIM_1st_CHANNEL_3st);
	
	while(T3_CH4_IC_IT_FLAG  == 0) HAL_Delay(0);//等待进入IC中断，即等待上升沿
	*value4 = (uint16_t)HAL_TIM_ReadCapturedValue(TOUCHPAD_TIM_1st,TOUCHPAD_TIM_1st_CHANNEL_4st);
	
	while(T2_CH3_IC_IT_FLAG  == 0) HAL_Delay(0);//等待进入IC中断，即等待上升沿
	*value5 = (uint16_t)HAL_TIM_ReadCapturedValue(TOUCHPAD_TIM_2nd,TOUCHPAD_TIM_2nd_CHANNEL_1st);
}

/****************************************************
 *
 * 读取n次,取最大值
 * n：连续获取的次数
 * 返回值：n次读数里面读到的最大读数值
 * 
 *****************************************************/
void TPAD_Get_MaxVal(uint8_t times)
{
	
	memset(TIM_CAP_VALUE_MAX,0,sizeof(TIM_CAP_VALUE_MAX));//清零MAX数组
  
	//重复times次读取值
	for(uint8_t i = 0; i < times; i++){
		TPAD_Get_Val(&TIM_CAP_VALUE_NOW[0], &TIM_CAP_VALUE_NOW[1], &TIM_CAP_VALUE_NOW[2], &TIM_CAP_VALUE_NOW[3], &TIM_CAP_VALUE_NOW[4]);//获取一次捕获值
		
		if(TIM_CAP_VALUE_NOW[i] > TIM_CAP_VALUE_MAX[i])//判断大小
			TIM_CAP_VALUE_MAX[i] = TIM_CAP_VALUE_NOW[i];
		
		HAL_Delay(0);	
	}
	
}

//计算与默认值的差
void TPAD_Get_Delta(void)
{
	for(uint8_t i = 0; i < 5; i++){
		TIM_CAP_VALUE_NOW_delta[i] = TIM_CAP_VALUE_NOW[i] - TIM_CAP_VALUE_DEFAULT[i];
	}
}



/********************************************************
*
* 初始化触摸按键
* 获得空载的时候触摸按键的取值.
* 返回值:0,初始化成功;1,初始化失败
*
*********************************************************/
uint8_t TPAD_Init(void)
{

  uint8_t sort_temp = 0;

	
  /* 以1MHz的频率计数  */
  //MX_TIM3_Init();
  HAL_TIM_IC_Start_IT(TOUCHPAD_TIM_1st,TOUCHPAD_TIM_1st_CHANNEL_1st);
	HAL_TIM_IC_Start_IT(TOUCHPAD_TIM_2nd,TOUCHPAD_TIM_2nd_CHANNEL_1st);
  
  /* 连续读取10次 */
  for(uint8_t i = 0; i < 10; i++){
    TPAD_Get_Val(&TIM_CAP_VALUE_BUFF[i], &TIM_CAP_VALUE_BUFF[10 + i], &TIM_CAP_VALUE_BUFF[20 + i], &TIM_CAP_VALUE_BUFF[30 + i], &TIM_CAP_VALUE_BUFF[40 + i]);
    HAL_Delay(0);	 
  }
	
//	//冒泡排序（有个奇怪现象，示波器探头插着并且有冒泡排序的时候，默认值算出来会有错，删除了冒泡排序就没问题了；示波器探头去掉的时候，无论有无冒泡排序，默认值计算都比较正常）
//	for(uint8_t m = 0; m < 4; m++){
//		for(uint8_t i = 0; i < 9; i++){
//			for(uint8_t j = 0; j < 9 - i; j++){
//				if(TIM_CAP_VALUE_BUFF[10*m + j] > TIM_CAP_VALUE_BUFF[10*m + j + 1]){
//					sort_temp = TIM_CAP_VALUE_BUFF[10*m + j];
//					TIM_CAP_VALUE_BUFF[10*m + j] = TIM_CAP_VALUE_BUFF[10*m + j + 1];
//					TIM_CAP_VALUE_BUFF[10*m + j + 1] = sort_temp;
//				}
//			}
//		}
//	}

	 /* 取中间的6个数据进行平均滤波 */
	memset(TIM_CAP_VALUE_DEFAULT,0,sizeof(TIM_CAP_VALUE_DEFAULT));//清零TIM_CAP_VALUE_DEFAULT数组
  

  for(uint8_t i = 0; i < 5; i++){//累加
		for(uint8_t j = 2; j < 8; j++){
			TIM_CAP_VALUE_DEFAULT[i] += TIM_CAP_VALUE_BUFF[10*i + j];
		}
		
	}
	
	
	for(uint8_t i = 0; i < 5; i++){//求平均
		TIM_CAP_VALUE_DEFAULT[i] /= 6;
	}

	
	sprintf((char *)send_string, "default1:%d, default2:%d, default3:%d, default4:%d, default5:%d\r\n",TIM_CAP_VALUE_DEFAULT[0], TIM_CAP_VALUE_DEFAULT[1], TIM_CAP_VALUE_DEFAULT[2], TIM_CAP_VALUE_DEFAULT[3], TIM_CAP_VALUE_DEFAULT[4]);//打印
	HAL_UART_Transmit_DMA(&huart1, send_string, strlen(send_string));
  	
  			   
}

//判断角度，注意：以LED1为角度0
void TPAD_Get_Degree()
{
	
	float right_left_delta = 0;//右偏移 - 左偏移
	float down_up_delta = 0;//下偏移 - 上偏移
	
	right_left_delta = TOUCH_DATA.RIGHT_DELTA - TOUCH_DATA.LEFT_DELTA;
	down_up_delta = TOUCH_DATA.DOWN_DELTA - TOUCH_DATA.UP_DELTA;
	if(right_left_delta == 0) right_left_delta = 0.0001;//防止作分母为0
	if(down_up_delta == 0) down_up_delta = 0.0001;//防止作分母为0
	

	//判断象限
	if(TOUCH_DATA.RIGHT_DELTA >= TOUCH_DATA.LEFT_DELTA){//右比左大，故在1、2象限，即按键的右半平面
	  if(TOUCH_DATA.DOWN_DELTA >= TOUCH_DATA.UP_DELTA){  //下比上大，故在1象限，即按键的右下
		  quadrant = 1; 
			TOUCH_DATA.TOUCH_DEGREE = 57.2958*atan(right_left_delta/down_up_delta);
		}

	  else{																						  //上比下大，故在2象限，即按键的右上
		  quadrant = 2;
			TOUCH_DATA.TOUCH_DEGREE = 180 + 57.2958*atan(right_left_delta/down_up_delta);
		}

	 
	}
	else{  																					  //左比右大，故在3、4象限，即按键的左半平面
	  if(TOUCH_DATA.DOWN_DELTA >= TOUCH_DATA.UP_DELTA){  //下比上大，故在4象限，即按键的左下
		  quadrant = 4;
			TOUCH_DATA.TOUCH_DEGREE = 360 + 57.2958*atan(right_left_delta/down_up_delta);
		}
	  else{                                             //上比下大，故在3象限，即按键的左上
		  quadrant = 3;
			TOUCH_DATA.TOUCH_DEGREE = 180 + 57.2958*atan(right_left_delta/down_up_delta);
		}
	}
	
	if(quadrant == 1 || quadrant == 2){
		if(TOUCH_DATA.TOUCH_DEGREE > 180)
			TOUCH_DATA.TOUCH_DEGREE -= 180;
	}
	
	if(quadrant == 3 || quadrant == 4){
		if(TOUCH_DATA.TOUCH_DEGREE < 180)
			TOUCH_DATA.TOUCH_DEGREE += 180;
	}
	

	
 
// //计算角度
//switch(quadrant){
//	 
//	case 1://右下
//		TOUCH_DATA.TOUCH_DEGREE = 57.2958*atan(right_left_delta/down_up_delta);
//		break;

//	case 2://右上
//		TOUCH_DATA.TOUCH_DEGREE = 180 + 57.2958*atan(right_left_delta/down_up_delta);

//		break;

//	case 3://左上
//		TOUCH_DATA.TOUCH_DEGREE = 180 + 57.2958*atan(right_left_delta/down_up_delta);

//		break;

//	case 4://左下
//		TOUCH_DATA.TOUCH_DEGREE = 360 + 57.2958*atan(right_left_delta/down_up_delta);

//		break;
//	 
// }


}

/*******************************************************************************
*
* 扫描触摸按键
* mode:0,不支持连续触发(按下一次必须松开才能按下一次);1,支持连续触发(可以一直按下)
* 返回值:0,没有按下;1,有按下;			
*
*******************************************************************************/
//阈值：捕获时间必须大于(tpad_default_val + TPAD_GATE_VAL),才认为是有效触摸.
#define TPAD_GATE_VAL 	20	
#define TPAD_GATE_VAL_CENTER 	10


void TPAD_Scan(uint8_t mode)
{

  
  uint8_t sample_times = 3;//默认采样次数为3次
	
	memset(Is_pressed,0,sizeof(Is_pressed));//清零按下结果数组

  if(mode){//模式判断，0-单按模式，1-连按模式
    sample_times = 6;//连按模式下，设置采样次数为6次
    memset(release_cnt,3,sizeof(release_cnt));//直接置松开次数为3，从而支持连按	  
  }
	
  TPAD_Get_MaxVal(sample_times);//获取当前捕获值，共获取sample_times次，取最大值

	
//	sprintf((char *)send_string, "delta: %d, now: %d, default: %d\r\n", rval - default_val, rval, default_val);	
//	HAL_UART_Transmit_DMA(&huart1, send_string, strlen(send_string));
	
	//外圈
	for(uint8_t i = 0; i < 4; i++){
		if(TIM_CAP_VALUE_NOW[i] > (TIM_CAP_VALUE_DEFAULT[i] + TPAD_GATE_VAL) && TIM_CAP_VALUE_NOW[i] < (10*TIM_CAP_VALUE_DEFAULT[i]))//限制感知范围：大于tpad_default_val+TPAD_GATE_VAL,且小于10倍tpad_default_val,则有效
		{
		
			if(release_cnt[i] == 3){//松开计数达到3次，则可以认为有效按下一次
				Is_pressed[i] = 1;//有效按下变量置一
				
			}
			
			release_cnt[i] = 0;//重置松开计数变量
		}	
	}
	//中间
	if(TIM_CAP_VALUE_NOW[4] > (TIM_CAP_VALUE_DEFAULT[4] + TPAD_GATE_VAL_CENTER) && TIM_CAP_VALUE_NOW[4] < (10*TIM_CAP_VALUE_DEFAULT[4]))//限制感知范围：大于tpad_default_val+TPAD_GATE_VAL,且小于10倍tpad_default_val,则有效
		{
		
			if(release_cnt[4] == 3){//松开计数达到3次，则可以认为有效按下一次
				Is_pressed[4] = 1;//有效按下变量置一
				
			}
			
			release_cnt[4] = 0;//重置松开计数变量
		}	
	
	
	
	
	
	//松开计数
	for(uint8_t i = 0; i < 5; i++){
		if(release_cnt[i] != 3) release_cnt[i]++;//松开计数变量递增直到3次
	}
	
	if(Is_pressed[0] + Is_pressed[1] + Is_pressed[2] + Is_pressed[3] + Is_pressed[4]){//至少一个键按下
		if(Is_pressed[4]){//按下的是中键
			if(LED_Circle_DATA_LAST != 0xffffffff)
				LED_Circle_All_On_Smooth(LED_Circle_DATA_LAST);//灯全亮
			else
				LED_Circle_All_On_Fast();

		}
		else{             //按下的是外环
			//认为外环按下了，以下开始计算角度
			TPAD_Get_Delta();//计算当前获取的捕获值与默认值的差距

			//0-RIGHT, 1-UP, 2-DOWN, 3-LEFT, 4-CENTER
			//记录偏移量
			TOUCH_DATA.UP_DELTA = TIM_CAP_VALUE_NOW_delta[1];
			TOUCH_DATA.RIGHT_DELTA = TIM_CAP_VALUE_NOW_delta[0];
			TOUCH_DATA.DOWN_DELTA = TIM_CAP_VALUE_NOW_delta[2];
			TOUCH_DATA.LEFT_DELTA = TIM_CAP_VALUE_NOW_delta[3];
			TOUCH_DATA.CENTER_DELTA = TIM_CAP_VALUE_NOW_delta[4];

			TPAD_Get_Degree();
			
			if(LED_Circle_DATA_LAST == 0xffffffff)//上一次是全亮
				LED_Circle_All_Off_Smooth_Degree(TOUCH_DATA.TOUCH_DEGREE);//这一次改为顺滑单亮
			else
				LED_Circle_Specific_Degree(TOUCH_DATA.TOUCH_DEGREE);
		}
			
		
	}
	else{//没有有效按下
		LED_Circle_All_Off_Fast();
	}

}	 
