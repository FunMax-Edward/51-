#include <reg51.h>
#include <intrins.h>
#include <math.h>

// 定义LTC1451引脚
sbit LTC_DIN = P3^0;
sbit LTC_CLK = P3^1;
sbit LTC_CS  = P3^2;

// 定义键盘行引脚 (虽然代码中使用P2整体赋值，但为了完整性也定义出来)
sbit P2_0 = P2^0;
sbit P2_1 = P2^1;
sbit P2_2 = P2^2;
sbit P2_3 = P2^3;

// 定义键盘列引脚
sbit P2_4 = P2^4;
sbit P2_5 = P2^5;
sbit P2_6 = P2^6;
sbit P2_7 = P2^7;

// 定义波形类型
#define WAVE_SQUARE   0
#define WAVE_TRIANGLE 1
#define WAVE_SAWTOOTH 2
#define WAVE_SINE     3

// 全局变量
unsigned char current_wave = WAVE_SQUARE; // 当前波形
unsigned char amplitude = 10;             // 幅度等级 (1-10)
unsigned int  freq_delay = 100;           // 频率延时 (越小频率越高)
unsigned char phase = 0;                  // 相位计数器 (0-63)

// 正弦波查找表 (64点, 12位精度)
code unsigned int sine_table[64] = {
    2048, 2248, 2447, 2642, 2831, 3013, 3185, 3346,
    3495, 3630, 3750, 3853, 3939, 4007, 4056, 4085,
    4095, 4085, 4056, 4007, 3939, 3853, 3750, 3630,
    3495, 3346, 3185, 3013, 2831, 2642, 2447, 2248,
    2048, 1848, 1649, 1454, 1265, 1083, 911,  750,
    601,  466,  346,  243,  157,  89,   40,   11,
    0,    11,   40,   89,   157,  243,  346,  466,
    601,  750,  911,  1083, 1265, 1454, 1649, 1848
};

// 简单的延时函数
void Delay(unsigned int t) {
    while(t--);
}

// 向LTC1451发送12位数据
// LTC1451: MSB First
void LTC1451_Write(unsigned int dat) {
    unsigned char i;
    
    // 应用幅度调节
    // dat = dat * amplitude / 10
    // 为了防止溢出，先除后乘或者使用long，这里简化处理
    unsigned long temp = (unsigned long)dat * amplitude / 10;
    dat = (unsigned int)temp;
    if(dat > 4095) dat = 4095;

    LTC_CS = 0; // 片选拉低，开始传输
    LTC_CLK = 0;
    
    for(i = 0; i < 12; i++) {
        // 发送最高位
        if(dat & 0x0800) 
            LTC_DIN = 1;
        else 
            LTC_DIN = 0;
        
        // 产生时钟上升沿
        LTC_CLK = 1;
        _nop_();
        LTC_CLK = 0;
        
        dat <<= 1; // 准备下一位
    }
    
    LTC_CS = 1; // 片选拉高，加载数据到DAC寄存器
}

// 键盘扫描函数
// 返回键值 1-8，无按键返回0
unsigned char Key_Scan() {
    unsigned char key = 0;
    
    // 扫描第一行 (Row A -> P2.0)
    // 对应按键: 7, 8, 9, /
    // 我们只关心 7, 8
    P2 = 0xFE; // 1111 1110
    if(P2 != 0xFE) {
        Delay(100); // 消抖
        if(P2 != 0xFE) {
            if(P2_4 == 0) key = 7; // Col 1
            if(P2_5 == 0) key = 8; // Col 2
        }
    }

    // 扫描第二行 (Row B -> P2.1)
    // 对应按键: 4, 5, 6, *
    P2 = 0xFD; // 1111 1101
    if(P2 != 0xFD) {
        Delay(100);
        if(P2 != 0xFD) {
            if(P2_4 == 0) key = 4; // Col 1
            if(P2_5 == 0) key = 5; // Col 2
            if(P2_6 == 0) key = 6; // Col 3
        }
    }

    // 扫描第三行 (Row C -> P2.2)
    // 对应按键: 1, 2, 3, -
    P2 = 0xFB; // 1111 1011
    if(P2 != 0xFB) {
        Delay(100);
        if(P2 != 0xFB) {
            if(P2_4 == 0) key = 1; // Col 1
            if(P2_5 == 0) key = 2; // Col 2
            if(P2_6 == 0) key = 3; // Col 3
        }
    }
    
    // 第四行 (Row D) 没有用到我们需要的功能键，略过
    
    return key;
}

// 处理按键功能
void Handle_Key(unsigned char key) {
    if(key == 0) return;

    switch(key) {
        case 1: current_wave = WAVE_SQUARE;   break; // 方波
        case 2: current_wave = WAVE_TRIANGLE; break; // 三角波
        case 3: current_wave = WAVE_SAWTOOTH; break; // 锯齿波
        case 4: current_wave = WAVE_SINE;     break; // 正弦波
        
        case 5: // 幅度增大
            if(amplitude < 10) amplitude++;
            break;
        case 6: // 幅度减小
            if(amplitude > 1) amplitude--;
            break;
            
        case 7: // 频率增大 (延时减小)
            if(freq_delay > 10) freq_delay -= 10;
            else if(freq_delay > 1) freq_delay--;
            break;
        case 8: // 频率减小 (延时增大)
            if(freq_delay < 500) freq_delay += 10;
            break;
    }
    
    // 简单的按键释放等待，防止一次按键触发多次
    // 在波形生成循环中，这可能会导致波形暂停，但在简单实验中是可以接受的
    // 为了体验更好，这里不做死循环等待，依靠扫描间隔
}

// 获取当前相位的波形数据
unsigned int Get_Wave_Sample() {
    unsigned int val = 0;
    
    switch(current_wave) {
        case WAVE_SQUARE:
            // 方波: 前半周期高电平，后半周期低电平
            if(phase < 32) val = 4095;
            else val = 0;
            break;
            
        case WAVE_TRIANGLE:
            // 三角波: 0->4095->0
            if(phase < 32) {
                // 上升: 0 -> 4095 (32步)
                val = (unsigned int)((unsigned long)phase * 4095 / 32);
            } else {
                // 下降: 4095 -> 0
                val = (unsigned int)((unsigned long)(64 - phase) * 4095 / 32);
            }
            break;
            
        case WAVE_SAWTOOTH:
            // 锯齿波: 0->4095
            val = (unsigned int)((unsigned long)phase * 4095 / 64);
            break;
            
        case WAVE_SINE:
            // 正弦波: 查表
            val = sine_table[phase];
            break;
    }
    return val;
}

void main() {
    unsigned int sample;
    unsigned char key_check_counter = 0;

    // 初始化引脚
    LTC_CS = 1;
    LTC_CLK = 0;

    while(1) {
        // 1. 获取当前波形数据
        sample = Get_Wave_Sample();
        
        // 2. 发送给DAC
        LTC1451_Write(sample);
        
        // 3. 更新相位
        phase++;
        if(phase >= 64) phase = 0;
        
        // 4. 频率控制延时
        Delay(freq_delay);
        
        // 5. 检查按键 (每隔几次循环检查一次，避免过于频繁影响波形)
        key_check_counter++;
        if(key_check_counter > 5) {
            unsigned char key = Key_Scan();
            if(key != 0) {
                Handle_Key(key);
                // 按键按下后稍微多延时一点避免抖动
                Delay(5000); 
            }
            key_check_counter = 0;
        }
    }
}
