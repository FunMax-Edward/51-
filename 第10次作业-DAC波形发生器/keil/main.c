#include <reg51.h>
#include <math.h>

#define uchar unsigned char
#define uint unsigned int
#define DA_DATA  P0    //DAC0832数据口
#define AMP_DEFAULT      5.0f   //默认幅值  单位：V
#define AMP_MAX          12.0f   //最大幅值为12
#define AMP_MIN          0.0f    //最小幅值
#define T                1000     //计时周期  单位：us
#define CYCLE_DEFAULT    1000    //默认正弦周期   单位：us
#define CYCLE_MAX        20000    //最大周期
#define CYCLE_MIN		 1000
#define PI               3.1415926f 

/****************************变量*******************************/
uint Angle = 0;   //角度  0-360
int time = 0;	    //计时
int cycle_T = 0;    //正弦周期
float Amp = 0.0f;
uchar wave_type = 0; // 0: 正弦波, 1: 三角波, 2: 锯齿波
int tem = 0; // 用于存储键盘输入的数字
float val = 0; // 用于存储计算后的幅值
uint timer = 0; // 用于存储计算后的周期
uchar flag = 0; // 0: 修改幅值, 1: 修改周期
bit equal_pressed = 0; // 等号键状态
 
//定义DAC0832接口
sbit DA_WR = P1^1;	 //写输入信号
sbit DA_CS = P1^0;   //片选信号
 
 
//定义按键接口
sbit key0 = P1^2;  //增大周期
sbit key1 = P1^3;  //减小周期
sbit key2 = P1^4;  //增大幅值
sbit key3 = P1^5;  //减小幅值
sbit key4 = P1^6;  //切换波形
 
//延时
void delayms(int x)
 {  uint i,j;
    for(i=x;i>0;i--)
	  for(j=110;j>0;j--);
 }
 
/**********************************
外设初始化函数
***********************************/
void da_init()	  
{
   DA_WR = 0;
   DA_CS = 0;
   DA_DATA = 0;
   key0 = 1;   //按键置高
   key1 = 1;   //按键置高
   key2 = 1;   //按键置高
   key3 = 1;   //按键置高
   key4 = 1;   //按键置高
}
/**********************************
定时器初始化函数
***********************************/
void init()	  
{
   TMOD = 0x01;	//设置定时器工作方式，第二位为定时器0
   TH0 = (65536 - T)/256; //定时器0高8位  定时时间1ms
   TL0 = (65536 - T)%256; //定时器0低8位
   TR0 = 1;	   //打开定时器
   ET0 = 1;	   //开定时器中断
   EA = 1;     //开总中断
}
 
/**********************************
按键检测函数
***********************************/
void key_check()
{
   /*按键端口置高*/
   key0 = 1;
   key1 = 1;
   key2 = 1;
   key3 = 1;
    key4 = 1;
 
   /*增大周期*/
   if(key0 == 0)
   {
   		delayms(5);	 //按键消抖
		if(key0 == 0)   
		{
		  cycle_T = cycle_T + 2000;   //每次增加2000us
		  /*限幅*/
		  if (cycle_T > CYCLE_MAX)
		  {
		  	cycle_T	=  CYCLE_MAX;
		  }
		}
		while(!key0);	//等待按键松开
   }
   /*减小周期*/
   if(key1 == 0)
   {
   		delayms(5);	 //按键消抖
		if(key1 == 0)   
		{
		  cycle_T = cycle_T - 2000;   //每次减小2000us
		  /*限幅*/
		  if (cycle_T < CYCLE_MIN)
		  {
		  	cycle_T	=  CYCLE_MIN;
		  }
		}
		while(!key1);	//等待按键松开
   }
   /*增大幅值*/
   if(key2 == 0)
   {
   		delayms(5);	 //按键消抖
		if(key2 == 0)   
		{
		  Amp = Amp + 1.0f;
		  if (Amp >= AMP_MAX)
		  	 Amp = AMP_MAX;
		}
		while(!key2);	//等待按键松开
   }
   /*减小幅值*/
   if(key3 == 0)
   {
   		delayms(5);	 //按键消抖
		if(key3 == 0)   
		{
		  Amp = Amp - 1.0f;
		  if (Amp <= AMP_MIN)
		  	 Amp = AMP_MIN;
		}
		while(!key3);	//等待按键松开
   }
    /*切换波形*/
   if(key4 == 0)
   {
       delayms(5);
       if (key4 == 0)
       {
           wave_type++;
           if (wave_type > 2)
           {
               wave_type = 0;
           }
       }
        while(!key4);
   }
 
} 
 
/*KeyPad 扫描函数*/
char keypad_scan() {
    char key = 0;
    unsigned char row, col;
	
    for (col = 0; col < 4; col++) {
		P2 = 0xff;
        P2 &= ~(0x10 << col); // P2 as column output 
        row = P2 & 0x0F;  //Read row state

        if (row != 0x0F) {
            while ((P2 & 0x0F) != 0x0F); // Wait for key release
            switch (col) {
                    case 0: // 第一列
                        if (row == 0x0E) key = '7';
                        else if (row == 0x0D) key = '4';
                        else if (row == 0x0B) key = '1';
                        else if (row == 0x07) key = 'n'; // ON/C key
                        break;
                    case 1: // 第二列
                        if (row == 0x0E) key = '8';
                        else if (row == 0x0D) key = '5';
                        else if (row == 0x0B) key = '2';
                        else if (row == 0x07) key = '0';
                        break;
                    case 2: // 第三列
                        if (row == 0x0E) key = '9';
                        else if (row == 0x0D) key = '6';
                        if (row == 0x0B) key = '3';
                        else if (row == 0x07) key = '=';
                        break;
					case 3:
						if (row == 0x0E) key = '/';
                        else if (row == 0x0D) key = '*';
                        if (row == 0x0B) key = '-';
                        else if (row == 0x07) key = '+';
                        break;
                    
                }
                return key; // 返回按键值
        }
    }
    return key; // 如果没有按键按下，则返回0
}


/*键盘按键处理函数*/
void key_pro()
{
	char key = 0;
	key = keypad_scan();
	switch(key)
	{
		case '+':
            // 切换波形
			wave_type++;
            if (wave_type > 2)
            {
                wave_type = 0;
            }
			break;
        case '/':
			// 切换设置模式
			if(flag == 0)
				flag = 1;
			else
				flag = 0;
             tem = 0;
			break;
        case 'n':
            // 恢复默认值
            Amp = AMP_DEFAULT;
            cycle_T = CYCLE_DEFAULT;
            wave_type = 0;
            tem = 0;
            val = 0;
            timer = 0;
            flag = 0;
            equal_pressed = 0;
            break;
		case '=':
             equal_pressed = 1;
             if(flag == 0) // 幅值
			{
				if(tem != 0) {
					val = (float)tem;
					if(val > AMP_MAX) val = AMP_MAX;
					if(val < AMP_MIN) val = AMP_MIN;
					Amp = val;
				}
				
			}
			else if (flag == 1) // 周期
			{
				if(tem != 0){
					timer = (uint)tem;
					if (timer > CYCLE_MAX) timer = CYCLE_MAX;
					if (timer < CYCLE_MIN) timer = CYCLE_MIN;
					cycle_T = timer;
				}
                
			}
             tem = 0;
			 break;
        // 数字输入
		case '0':
			if(tem<10000)
				tem = tem*10 + 0;
			break;
		case '1':
			if(tem<10000)
				tem = tem*10 + 1;
			break;
		case '2':
			if(tem<10000)
				tem = tem*10 + 2;
			break;
		case '3':
			if(tem<10000)
				tem = tem*10 + 3;
			break;
		case '4':
			if(tem<10000)
				tem = tem*10 + 4;
			break;
		case '5':
			if(tem<10000)
				tem = tem*10 + 5;
			break;
		case '6':
			if(tem<10000)
				tem = tem*10 + 6;
			break;
		case '7':
			if(tem<10000)
				tem = tem*10 + 7;
			break;
		case '8':
			if(tem<10000)
				tem = tem*10 + 8;
			break;
		case '9':
			if(tem<10000)
				tem = tem*10 + 9;
			break;
	}
}
 
/**********************************
正弦波发生函数
***********************************/
void sine_wave()
{
	float sinAngle = 0.0f;
 
	Angle ++;   //角度自加
	if (Angle >= 360)
		Angle = 0;	
	sinAngle = sin(((float)Angle * PI / 180.0f));   //求角度对应的正弦值  返回[-1,1] 
	sinAngle = sinAngle * Amp / AMP_MAX;     //按照幅值范围等比例放大缩小
	DA_DATA	 = (int)(((sinAngle + 1.0f) / 2.0f) * 255.0f);
}

/**********************************
三角波发生函数
***********************************/
void triangle_wave()
{
	float triangleVal = 0.0f;
	if(Angle < 180)
	{
	    triangleVal = (float)Angle / 180.0f;
	}
	else
	{
		triangleVal = 1.0f - (float)(Angle - 180.0f) / 180.0f;
	}
	triangleVal = triangleVal * Amp / AMP_MAX;
    DA_DATA = (int)(triangleVal * 255.0f);
	Angle++;
    if (Angle >= 360)
	    Angle = 0;
}

/**********************************
锯齿波发生函数
***********************************/
void sawtooth_wave()
{
    float sawtoothVal = (float)Angle / 360.0f;
    sawtoothVal = sawtoothVal * Amp / AMP_MAX;
    DA_DATA = (int)(sawtoothVal * 255.0f);
    Angle++;
    if (Angle >= 360)
        Angle = 0;
}
/**********************************
波形选择函数
***********************************/
void wave()
{
    switch (wave_type)
    {
    case 0:
        sine_wave();
        break;
    case 1:
        triangle_wave();
        break;
    case 2:
        sawtooth_wave();
        break;
    default:
        break;
    }
}
 
void main()
{  
   init(); //定时器初始化
   cycle_T = CYCLE_DEFAULT;  //初始化为默认正弦周期
   Amp = AMP_DEFAULT;       //初始化为默认幅值     
   da_init();    
   while(1)
   {  
     key_check();
     key_pro(); 
   }
}
 


void T0_time() interrupt 1
{
	TH0 = (65536 - T)/256; //定时器0高8位  定时时间1ms
    TL0 = (65536 - T)%256; //定时器0低8位
	time ++;
	if (time > (cycle_T / T))   //0.1ms
	{
	   time = 0;
	   wave();	  //波形发生函数
	}	
}