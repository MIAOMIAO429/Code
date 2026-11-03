#include <REGX52.H>

#include "Display.h"
/* 每个数字重复扫描的次数，越大显示停留越久（一次扫描约 4ms） */
#define SHOW_REPEAT 20

void main(void)
{
    uchar i;
    unsigned int num;

    /* 数码管初始化 */
    Display_Init();

    while(1)
    {
        /* 依次显示 0 ~ 999 */
        for(num = 0; num < 1000; num++)
        {
            /* 把数字拆成 4 位，写入显示缓冲区 */
            Display_ShowNumber(num);

            /* 重复扫描，让当前数字在数码管上停留一段时间 */
            for(i = 0; i < SHOW_REPEAT; i++)
            {
                Display_Scan();
            }
        }
    }
}