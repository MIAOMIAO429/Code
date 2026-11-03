#include <reg52.h>
#include "Display.h"
#include "Delay.h"

/* 计算 base 的 exp 次方，用于按位拆分数字 */
static unsigned int Display_Pow(uchar base, uchar exp);

/* 共阳数码管段码表：0~9 对应 a~g 各段，位 0 有效 
    code 关键字表示该数组存储在 Flash 中，节省 RAM 空间
*/
uchar code seg_table[] = {
    0xC0, 0xF9, 0xA4, 0xB0, 0x99,
    0x92, 0x82, 0xF8, 0x80, 0x90
};

/* 显示缓冲区，上电默认全 0 */
uchar disp_buf[DISP_DIGITS] = {0, 0, 0, 0};

void Display_Init(void)
{
    SEG_PORT = 0xFF;      /* 共阳：段码全 1，所有段熄灭 */
    DIG_PORT |= DIG_MASK; /* 位选全 1，所有位关闭 */
}

void Display_Scan(void)
{
    uchar i;
    for(i = 0; i < DISP_DIGITS; i++)
    {
        SEG_PORT = seg_table[disp_buf[i]];                    /* 送该位的段码 */
        DIG_PORT = (uchar)((DIG_PORT | DIG_MASK) & ~(1 << i)); /* 拉低第 i 位位选，选中该位 */
        Delay_ms(1);                                          /* 点亮约 1ms，保证亮度均匀 */
        DIG_PORT |= DIG_MASK;                                 /* 关闭所有位，消隐防止拖影 */
    }
}

void Display_SetDigit(uchar position, uchar num)
{
    if(position < DISP_DIGITS && num < 10) /* 位号和数字都合法才写入 */
    {
        disp_buf[position] = num;
    }
}
// 将一个十进制数字拆分为各个位的数字，存入显示缓冲区
// 数字范围：0~9999，超出范围则显示 9999
void Display_ShowNumber(unsigned int num)
{
    uchar i;
    for(i = 0; i < DISP_DIGITS; i++)
    {
        /* 取第 i 位对应的十进制数字 */
        disp_buf[i] = (uchar)((num / Display_Pow(10, DISP_DIGITS - 1 - i)) % 10);
    }
}
// 计算 base 的 exp 次方，用于按位拆分数字
static unsigned int Display_Pow(uchar base, uchar exp)
{
    unsigned int result = 1;
    while(exp--) /* 连乘 exp 次 */
        result *= base;
    return result;
}