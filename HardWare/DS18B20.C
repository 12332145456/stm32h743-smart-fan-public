#include "ds18b20.h"


static void DS18B20_Delay_Us(uint32_t us) // zxy OK
{
	 uint32_t reload = SysTick->LOAD + 1;
    uint32_t ticks = us * (SystemCoreClock / 1000000);
    uint32_t start = SysTick->VAL;
    uint32_t elapsed = 0;
    
    while(elapsed < ticks)
    {
        uint32_t current = SysTick->VAL;
        
        if(current <= start)
            elapsed += start - current;
        else
            elapsed += start + (reload - current);
        
        start = current;
    }	 
}
 
 
/**
 * @brief 复位 DS18B20
 * @note  复位时序：主机拉低总线 ≥480us，然后释放总线
 *        等待 DS18B20 拉低总线作为应答信号
 */
void DS18B20_Rst(void)	   
{                 
    DS18B20_IO_OUT(); 	// 配置DQ引脚为推挽输出
    DS18B20_DQ_LOW();   // 拉低总线
    DS18B20_Delay_Us(750);  // 保持低电平750us（满足>480us要求）
    DS18B20_DQ_HIGH();  // 释放总线
    DS18B20_Delay_Us(15);   // 等待15us，等待DS18B20发送应答
}

/**
 * @brief 检测 DS18B20 是否存在
 * @note  主机发送复位信号后，DS18B20 会在 15~60us 内拉低总线 60~240us 作为应答
 * @retval 0 设备存在
 * @retval 1 设备不存在或通信失败
 */
uint8_t DS18B20_Check(void) 	   
{   
    uint8_t retry = 0;
    DS18B20_IO_IN(); 	// 切换为输入模式，释放总线

    // 等待DS18B20拉低总线（应答信号）
    while (DS18B20_DQ_READ() && retry < 200)
    {
        retry++;
        DS18B20_Delay_Us(1);
    };	 
    if (retry >= 200) return 1;  // 超时，无设备响应

    retry = 0;
    // 等待DS18B20释放总线
    while (!DS18B20_DQ_READ() && retry < 240)
    {
        retry++;
        DS18B20_Delay_Us(1);
    };
    if (retry >= 240) return 1;  // 应答信号异常

    return 0;  // 检测正常
}

/**
 * @brief 读取 1 个 bit
 * @note  主机拉低总线 ≥1us，然后释放总线，
 *        在 15us 内采样总线电平获取 bit 值
 * @retval 读取到的 bit 值（0 或 1）
 */
uint8_t DS18B20_Read_Bit(void) 	 
{
    uint8_t data;
    DS18B20_IO_OUT(); 	// 配置为输出
    DS18B20_DQ_LOW();   // 拉低总线 2us
    DS18B20_Delay_Us(2);
    DS18B20_DQ_HIGH();  // 释放总线
    DS18B20_IO_IN();    // 切换为输入
    DS18B20_Delay_Us(12);  // 延时12us后采样

    data = DS18B20_DQ_READ() ? 1 : 0;  // 读取总线电平
    DS18B20_Delay_Us(50);  // 等待读时序结束
    return data;
}

/**
 * @brief 读取 1 个字节（低位先行）
 * @note  DS18B20 数据传输是低位在前
 * @retval 读取到的字节数据
 */
uint8_t DS18B20_Read_Byte(void)     
{        
    uint8_t i, j, dat = 0;
    for (i = 1; i <= 8; i++) 
    {
        j = DS18B20_Read_Bit();
        dat = (j << 7) | (dat >> 1);  // 拼接数据（低位先行）
    }						    
    return dat;
}

/**
 * @brief 写 1 个字节
 * @note  写 0：拉低总线 ≥60us
 *        写 1：拉低总线 ≥1us，然后释放总线
 * @param dat 要写入的字节
 */
void DS18B20_Write_Byte(uint8_t dat)     
{             
    uint8_t j;
    uint8_t testb;
    DS18B20_IO_OUT(); 	// 配置为输出
    
    for (j = 1; j <= 8; j++) 
    {
        testb = dat & 0x01;  // 取最低位
        dat = dat >> 1;      // 右移准备下一位
        
        if (testb)  // 写 1
        {
            DS18B20_DQ_LOW();	
            DS18B20_Delay_Us(2);                            
            DS18B20_DQ_HIGH();
            DS18B20_Delay_Us(60);             
        }
        else  // 写 0
        {
            DS18B20_DQ_LOW();	
            DS18B20_Delay_Us(60);             
            DS18B20_DQ_HIGH();
            DS18B20_Delay_Us(2);                          
        }
    }
}

/**
 * @brief 启动温度转换
 * @note  发送跳过ROM指令(0xCC)，然后发送启动转换指令(0x44)
 */
void DS18B20_Start(void) 
{   						               
    DS18B20_Rst();	   
    DS18B20_Check();	 
    DS18B20_Write_Byte(0xCC);	// 跳过ROM（单设备时使用）
    DS18B20_Write_Byte(0x44);	// 启动温度转换
} 

/**
 * @brief 初始化 DS18B20
 * @note  使能GPIO时钟，配置引脚，复位并检测设备
 * @retval 0 初始化成功
 * @retval 1 初始化失败
 */
uint8_t DS18B20_Init(void)
{
    __HAL_RCC_GPIOB_CLK_ENABLE();	// 使能GPIOB时钟
    
    DS18B20_IO_OUT();  // 配置为推挽输出
    
    DS18B20_Rst();  
    return DS18B20_Check();  // 返回检测结果
}  

/**
 * @brief 读取温度
 * @note  读取温度寄存器(0xBE)，组合高低字节，处理补码，转换为实际温度
 * @retval 温度值（扩大10倍，如123表示12.3℃）
 */
float DS18B20_GetTemF(void)
{
    uint8_t TL, TH;  // 温度低8位、高8位
    int16_t tem;     // 温度值
	  float Tempe;
    
    DS18B20_Start();  			// 启动温度转换
    DS18B20_Rst();               // 复位
    DS18B20_Check();	 			// 检测设备
    DS18B20_Write_Byte(0xCC);	// 跳过ROM
    DS18B20_Write_Byte(0xBE);	// 读暂存器
    
    TL = DS18B20_Read_Byte(); 	// 读低8位
    TH = DS18B20_Read_Byte(); 	// 读高8位
    
    // 处理正负温度
    if (TH > 7)  // 负温度（符号位为1）
    {
        TH = ~TH;  // 取反
        TL = ~TL; 
        tem = -((TH << 8) | TL);  // 计算负值
    }
    else  // 正温度
    {
        tem = (TH << 8) | TL;  // 组合高低字节
    }
    
    Tempe = tem * 0.0625;  // 转换为实际温度（0.0625℃/LSB）
    return Tempe;    
}
