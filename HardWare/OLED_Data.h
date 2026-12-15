#ifndef __OLED_DATA_H
#define __OLED_DATA_H

#include <stdint.h>

/*字符集定义*/
/*以下两个宏定义只可解除其中一个的注释*/
//#define OLED_CHARSET_UTF8			//定义字符集为UTF8
#define OLED_CHARSET_GB2312		//定义字符集为GB2312

/*字模基本单元*/
typedef struct 
{
	
#ifdef OLED_CHARSET_UTF8			//定义字符集为UTF8
	char Index[5];					//汉字索引，空间为5字节
#endif
	
#ifdef OLED_CHARSET_GB2312			//定义字符集为GB2312
	char Index[3];					//汉字索引，空间为3字节
#endif
	
	uint8_t Data[32];				//字模数据
} ChineseCell_t;

/*ASCII字模数据声明*/
extern const uint8_t OLED_F8x16[][16];
extern const uint8_t OLED_F6x8[][6];

/*汉字字模数据声明*/
extern const ChineseCell_t OLED_CF16x16[];

/*图像数据声明*/
extern const uint8_t Diode[];
/*按照上面的格式，在这个位置加入新的图像数据声明*/
//...
extern const uint8_t Battery[];


extern const uint8_t kun1[];
extern const uint8_t kun2[];
extern const uint8_t kun3[];
extern const uint8_t kun4[];
extern const uint8_t kun5[];
extern const uint8_t kun6[];
extern const uint8_t kun7[];
extern const uint8_t kun8[];
extern const uint8_t kun9[];
extern const uint8_t kun10[];
extern const uint8_t kun11[];
extern const uint8_t kun12[];
extern const uint8_t kun13[];
extern const uint8_t kun14[];
extern const uint8_t kun15[];
extern const uint8_t kun16[];
extern const uint8_t kun17[];
extern const uint8_t kun18[];
extern const uint8_t kun19[];
extern const uint8_t kun20[];
extern const uint8_t kun21[];
extern const uint8_t kun22[];
extern const uint8_t kun23[];
extern const uint8_t kun24[];
extern const uint8_t kun25[];
extern const uint8_t kun26[];
extern const uint8_t kun27[];
extern const uint8_t kun28[];
extern const uint8_t kun29[];
extern const uint8_t kun30[];
extern const uint8_t kun31[];
extern const uint8_t kun32[];
extern const uint8_t kun33[];
extern const uint8_t kun34[];
extern const uint8_t kun35[];
extern const uint8_t kun36[];
extern const uint8_t kun37[];
extern const uint8_t kun38[];
extern const uint8_t kun39[];
extern const uint8_t kun40[];
extern const uint8_t kun41[];
extern const uint8_t kun42[];
extern const uint8_t kun43[];
extern const uint8_t kun44[];
extern const uint8_t kun45[];
extern const uint8_t kun46[];
extern const uint8_t kun47[];
extern const uint8_t kun48[];
extern const uint8_t kun49[];
extern const uint8_t kun50[];
extern const uint8_t kun51[];
extern const uint8_t kun52[];
extern const uint8_t kun53[];
extern const uint8_t kun54[];
extern const uint8_t kun55[];
extern const uint8_t kun56[];
extern const uint8_t kun57[];
extern const uint8_t kun58[];
extern const uint8_t kun59[];
extern const uint8_t kun60[];



#endif


