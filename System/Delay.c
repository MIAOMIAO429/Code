/**
  * @brief  延时函数，xms 约等于延时 x 毫秒（11.0592MHz，STC15 1T）
  * @param  xms 延时的毫秒数
  * @retval 无
  */
void Delay(unsigned int xms)
{
	unsigned char i, j;
	while (xms--)
	{
		i = 2;
		j = 169;
		do
		{
			while (--j);
		} while (--i);
	}
}

/**
  * @brief  毫秒级延时（Delay 的封装，便于调用）
  * @param  ms 延时的毫秒数
  * @retval 无
  */
void delay_ms(unsigned int ms)
{
	Delay(ms);
}

/**
  * @brief  微秒级延时（粗略）
  * @param  us 延时的微秒数
  * @retval 无
  */
void delay_us(unsigned int us)
{
	while (us--);
}