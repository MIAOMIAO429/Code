#ifndef __Display_H__
#define __Display_H__



/* 数码管位数：4 位 */
#define DISP_DIGITS 4

/* 段码输出口：a~dp 接 P2.0~P2.7 */
#define SEG_PORT P2
/* 位选输出口：4 位位选接该口低 4 位，经 PNP 三极管驱动，低电平选通 */
#define DIG_PORT P3
/* 位选有效位掩码：只操作低 4 位，不影响该口高 4 位 */
#define DIG_MASK 0x0F

typedef unsigned char uchar;

/* 显示缓冲区：下标为位号，值为该位要显示的数字 0~9 */
extern uchar disp_buf[DISP_DIGITS];

/* 初始化：关闭所有段和所有位 */
void Display_Init(void);
/* 动态扫描：需在主循环中反复调用 */
void Display_Scan(void);
/* 设置指定位的数字（position: 位号 0~3，num: 数字 0~9） */
void Display_SetDigit(uchar position, uchar num);
/* 一次性显示一个多位数字（按位拆分到显示缓冲区） */
void Display_ShowNumber(unsigned int num);

#endif