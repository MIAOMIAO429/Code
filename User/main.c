/*******************************************************************************
 * AD/DA 转换实验（MCP3201 + TLC5615）
 * AD 数字量转换为模拟电压，DAC 数字量转换为模拟电压
 * DAC 输出模拟电压，ADC 采集模拟电压
 * 单片机型号：STC15W4K32S4（内部 IRC 主时钟，11.0592 MHz，1T）
 * 开发环境：Keil uVision5 + Proteus 仿真
 *
 * 硬件连接（与 Proteus 原理图一致）：
 *   ADC MCP3201：CLK → P0.0，DOUT(DAT) → P0.1，CS(ADCS) → P0.2
 *   DAC TLC5615：CLK → P0.0，DIN(DAT)  → P0.1，CS(DACS) → P0.3
 *   按键 K1~K4 →  P3.0 ~ P3.3（独立按键，一端接地，按下为低电平）
 *   LCD1602  数据口 D0~D7 → P2.0 ~ P2.7
 *               RS → P4.1，RW → P4.2，E(EN) → P4.4
 *
 * 功能：
 *   K1：设定输出电压 0.00V
 *   K2：设定输出电压 2.50V
 *   K3：输出电压 +0.10V（上限 5.00V）
 *   K4：输出电压 -0.10V（下限 0.00V）
 *   单片机通过 TLC5615 输出对应模拟电压，同时用 MCP3201 采集回读电压，
 *   LCD1602 第一行显示设定电压与 DAC 数字量，第二行显示回读电压与 ADC 数字量。
 ******************************************************************************/

#include <STC15F2K60S2.H>
#include "Delay.h"
#include "LCD1602.h"

typedef unsigned char u8;
typedef unsigned int  u16;
typedef unsigned long u32;

/* 独立按键 */
sbit K1 = P3^0;
sbit K2 = P3^1;
sbit K3 = P3^2;
sbit K4 = P3^3;

/* AD/DA 共用的时钟与数据线（MCP3201 与 TLC5615 分时复用） */
sbit CLK  = P0^0;   /* 串行时钟 */
sbit DAT  = P0^1;   /* 串行数据（读 ADC / 写 DAC） */
sbit ADCS = P0^2;   /* MCP3201 片选（低有效） */
sbit DACS = P0^3;   /* TLC5615 片选（低有效） */

u8  key = 0;    /* 当前按键编号 1~4，无键按下为 0 */
u16 vo  = 0;    /* 设定输出电压，单位 0.01V（0~500 对应 0.00~5.00V） */
u16 dac = 0;    /* 送给 TLC5615 的数字量 0~1023 */
u16 adc = 0;    /* MCP3201 采集值 0~4095 */
u16 vi  = 0;    /* 回读输入电压，单位 0.01V */

/**
  * @brief  按键扫描（状态变化法消抖）
  *         静态局部变量 mk1~mk4 记录上一次按键电平，
  *         仅当"上次为高、本次为低"时认为按键被按下，返回 1~4；
  *         按键释放后需再次按下才会返回新值，避免一次按住反复触发。
  * @param  无
  * @retval 0 无有效按键；1=K1；2=K2；3=K3；4=K4
  */
u8 GetKey(void)
{
	static u8 mk1 = 1, mk2 = 1, mk3 = 1, mk4 = 1;
	u8 k = 0;
	if ((mk1 == 1) && (K1 == 0)) k = 1;
	if ((mk2 == 1) && (K2 == 0)) k = 2;
	if ((mk3 == 1) && (K3 == 0)) k = 3;
	if ((mk4 == 1) && (K4 == 0)) k = 4;
	mk1 = K1; mk2 = K2; mk3 = K3; mk4 = K4;
	return k;
}

/**
  * @brief  读取 MCP3201（12 位 SPI ADC）
  *         拉低 ADCS 启动转换，随后在时钟上升沿逐位读取数据，
  *         共读 15 个时钟（1 个无效位 + 12 数据位 + 2 个冗余位），
  *         最后取低 12 位作为有效结果。
  * @param  无
  * @retval 12 位 ADC 采样值 0~4095
  */
u16 MCP3201(void)
{
	u8  i;
	u16 x = 0;

	CLK  = 0;
	DAT  = 1;       /* 释放数据线，切换为准双向口输入状态 */
	ADCS = 0;       /* 拉低片选，启动一次转换 */
	for (i = 0; i < 15; i++)
	{
		CLK = 1;
		x <<= 1;
		if (DAT == 1) x++;
		CLK = 0;
	}
	ADCS = 1;       /* 拉高片选，结束本次读取 */
	return (x & 0x0FFF);
}

/**
  * @brief  向 TLC5615（10 位 SPI DAC）写入数据
  *         12 位串行帧：先发送 10 位数据（高位在前），再补 2 个 0。
  *         数据在时钟上升沿移入，片选拉高后锁存并输出模拟量。
  * @param  j 要输出的数字量 0~1023
  * @retval 无
  */
void TLC5615(u16 j)
{
	u8 i;

	CLK  = 0;
	DACS = 0;           /* 拉低片选 */
	j <<= 6;            /* 10 位数据左移 6 位，对齐到高 10 位 */
	for (i = 0; i < 12; i++)
	{
		DAT = (j & 0x8000) ? 1 : 0;  /* 先输出当前最高位 */
		j <<= 1;
		CLK = 0;
		CLK = 1;        /* 上升沿将数据移入 TLC5615 */
	}
	CLK  = 0;
	DACS = 1;           /* 拉高片选，锁存并输出模拟量 */
}

/**
  * @brief  在 LCD1602 指定位置显示电压值，格式为 X.XX
  * @param  line 行号（1 或 2）
  * @param  col  起始列号（1~16）
  * @param  v    电压值，单位 0.01V（0~500 对应 0.00~5.00V）
  * @retval 无
  */
void LCD_ShowVolt(u8 line, u8 col, u16 v)
{
	LCD_ShowChar(line, col,     '0' + v / 100);
	LCD_ShowChar(line, col + 1, '.');
	LCD_ShowChar(line, col + 2, '0' + (v / 10) % 10);
	LCD_ShowChar(line, col + 3, '0' + v % 10);
}

/**
  * @brief  主程序入口
  *         完成 IO 口初始化、LCD 初始化后进入死循环：
  *           - 扫描按键，修改设定输出电压 vo；
  *           - 将 vo 换算为数字量写入 TLC5615 输出模拟电压；
  *           - 用 MCP3201 采集回读电压，换算为实际电压值；
  *           - LCD1602 实时刷新显示。
  * @param  无
  * @retval 无
  */
void main(void)
{
	P0M0 = 0x0D; P0M1 = 0x00;    /* P0.0/0.2/0.3 推挽输出，P0.1 准双向(数据线) */
	P2M0 = 0xFF; P2M1 = 0x00;    /* P2 推挽输出 → LCD 数据总线 */
	P3M0 = 0x00; P3M1 = 0x00;    /* P3 准双向 → 按键输入 */
	P4M0 |= 0x16; P4M1 &= ~0x16; /* P4.1(RS)/P4.2(RW)/P4.4(E) 推挽 */

	LCD_Init();
	LCD_ShowString(1, 1, "VO=     DAC=    ");
	LCD_ShowString(2, 1, "VI=     ADC=    ");

	while (1)
	{
		key = GetKey();
		if (key > 0)
		{
			switch (key)
			{
				case 1: vo = 0;               break;   /* K1：0.00V */
				case 2: vo = 250;             break;   /* K2：2.50V */
				case 3: if (vo <= 490) vo += 10; break; /* K3：+0.10V */
				case 4: if (vo >= 10)  vo -= 10; break; /* K4：-0.10V */
			}
		}

		dac = (u16)(((u32)vo * 1024) / 500);
		if (dac > 1023) dac = 1023;
		TLC5615(dac);

		adc = MCP3201();
		vi  = (u16)(((u32)adc * 500) / 4095);

		LCD_ShowVolt(1, 4,  vo);
		LCD_ShowNum(1, 13, dac, 4);
		LCD_ShowVolt(2, 4,  vi);
		LCD_ShowNum(2, 13, adc, 4);

		delay_ms(100);
	}
}