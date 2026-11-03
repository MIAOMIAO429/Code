#include "Delay.h"

void Delay_us(unsigned int us)
{
    unsigned int i;
    for(i = us; i > 0; i--);
}

void Delay_ms(unsigned int ms)
{
	unsigned int i,j;
	for(i = ms; i > 0; i--)
		for(j = 110; j > 0; j--);
}