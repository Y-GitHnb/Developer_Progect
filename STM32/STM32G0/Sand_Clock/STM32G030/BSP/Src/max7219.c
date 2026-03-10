#include "max7219.h"

uint8_t max7219_bright = 2;

/// @brief 向 MAX7219 写入读出字节
/// @param txData 写入的8位数据
/// @return rxData 接收的8位数据
uint8_t Write_Max7219_byte(uint8_t txData)
{
	uint8_t rxData = 0;
	HAL_SPI_TransmitReceive(&MAX7219_SPI, &txData, &rxData, 1, 1000);
	return rxData;
}

/// @brief 向 MAX7219 写入数据（初始化使用）
/// @param address1 第一个地址
/// @param dat1 对应写第一个数据
void Write_Max7219_Init(uint8_t address, uint8_t data)
{
	uint8_t i;

	SPI1_NSS1(0);
	for (i = 0; i < MAX7219_NUM; i++)
	{
		Write_Max7219_byte(address); // 写入地址，即数码管编号
		Write_Max7219_byte(data);	 // 写入数据，即数码管显示数字
	}
	SPI1_NSS1(1);

	SPI1_NSS2(0);
	for (i = 0; i < MAX7219_NUM; i++)
	{
		Write_Max7219_byte(address); // 写入地址，即数码管编号
		Write_Max7219_byte(data);	 // 写入数据，即数码管显示数字
	}
	SPI1_NSS2(1);
}

/// @brief 初始化
/// @param
void MAX7219_Init(void)
{
	__HAL_SPI_ENABLE(&hspi1);

	Write_Max7219_Init(DECODE_MODE, 0x00);		   // 译码方式：BCD码
	Write_Max7219_Init(INTENSITY, max7219_bright); // 亮度
	Write_Max7219_Init(SCAN_LIMIT, 0x07);		   // 扫描界限；8个数码管显示
	Write_Max7219_Init(SHUTDOWN, 0x01);			   // 掉电模式：0，普通模式：1
	Write_Max7219_Init(DISPLAY_TEST, 0x00);		   // 显示测试：1；测试结束，正常显示：0
}

/// @brief 向 MAX7219 写入数据
/// @param address1 第一个地址
/// @param dat1 对应写第一个数据
void Write_Max7219_Data1(uint8_t address, uint8_t data)
{
	SPI1_NSS1(0);
	Write_Max7219_byte(address); // 写入地址，数码管编号
	Write_Max7219_byte(data);	 // 写入数据，数码管显示数字
	SPI1_NSS1(1);
}

/// @brief 向 MAX7219 写入数据
void Write_Max7219_Data2(uint8_t address, uint8_t data)
{
	SPI1_NSS2(0);
	Write_Max7219_byte(address); // 写入地址，数码管编号
	Write_Max7219_byte(data);	 // 写入数据，数码管显示数字
	SPI1_NSS2(1);
}

/// @brief 改变亮度
/// @param chage_bright 亮度值（0-15）
void Write_Max7219_Bright(uint8_t chage_bright)
{
	if ((chage_bright > 0) && (chage_bright < 0x0F))
		Write_Max7219_Init(INTENSITY, chage_bright);
}
