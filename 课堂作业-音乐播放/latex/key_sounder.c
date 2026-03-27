#include <reg51.h>

sbit Sounder = P3^0;
sbit Key_P1_0 = P1^0;
sbit Key_P1_1 = P1^1;
sbit Key_P1_2 = P1^2;
sbit Key_P1_3 = P1^3;
sbit Key_P1_4 = P1^4;
sbit Key_P1_5 = P1^5;
sbit Key_P1_6 = P1^6;

// 中音 Do, Re, Mi, Fa, Sol, La, Si 对应的定时器重载值 (12MHz晶振)
// 频率 f = 1 / (2 * (65536 - reload_value) * (12/12000000))
// reload_value = 65536 - 500000 / f
unsigned int FreqTable[] = {
    63628, // Do (262Hz)
    63836, // Re (294Hz)
    64016, // Mi (330Hz)
    64100, // Fa (349Hz)
    64260, // Sol (392Hz)
    64400, // La (440Hz)
    64520  // Si (494Hz)
};

volatile unsigned char reloadHi, reloadLo;

void Timer0_Init();
void delay_ms(unsigned int ms);

void main() {
    Timer0_Init(); // 初始化定时器0
    EA = 1;        // 开放总中断

    while (1) {
        if (Key_P1_0 == 0) {
            delay_ms(10); // 消抖
            if (Key_P1_0 == 0) {
                TR0 = 0; // 先停止定时器，防止重载时出错
                reloadHi = FreqTable[0] >> 8;
                reloadLo = FreqTable[0] & 0xFF;
                TH0 = reloadHi;
                TL0 = reloadLo;
                TR0 = 1; // 启动定时器
                while(Key_P1_0 == 0); // 等待按键松开
                TR0 = 0; // 松开后关闭定时器
            }
        } else if (Key_P1_1 == 0) {
            delay_ms(10);
            if (Key_P1_1 == 0) {
                TR0 = 0;
                reloadHi = FreqTable[1] >> 8;
                reloadLo = FreqTable[1] & 0xFF;
                TH0 = reloadHi;
                TL0 = reloadLo;
                TR0 = 1;
                while(Key_P1_1 == 0);
                TR0 = 0;
            }
        } else if (Key_P1_2 == 0) {
            delay_ms(10);
            if (Key_P1_2 == 0) {
                TR0 = 0;
                reloadHi = FreqTable[2] >> 8;
                reloadLo = FreqTable[2] & 0xFF;
                TH0 = reloadHi;
                TL0 = reloadLo;
                TR0 = 1;
                while(Key_P1_2 == 0);
                TR0 = 0;
            }
        } else if (Key_P1_3 == 0) {
            delay_ms(10);
            if (Key_P1_3 == 0) {
                TR0 = 0;
                reloadHi = FreqTable[3] >> 8;
                reloadLo = FreqTable[3] & 0xFF;
                TH0 = reloadHi;
                TL0 = reloadLo;
                TR0 = 1;
                while(Key_P1_3 == 0);
                TR0 = 0;
            }
        } else if (Key_P1_4 == 0) {
            delay_ms(10);
            if (Key_P1_4 == 0) {
                TR0 = 0;
                reloadHi = FreqTable[4] >> 8;
                reloadLo = FreqTable[4] & 0xFF;
                TH0 = reloadHi;
                TL0 = reloadLo;
                TR0 = 1;
                while(Key_P1_4 == 0);
                TR0 = 0;
            }
        } else if (Key_P1_5 == 0) {
            delay_ms(10);
            if (Key_P1_5 == 0) {
                TR0 = 0;
                reloadHi = FreqTable[5] >> 8;
                reloadLo = FreqTable[5] & 0xFF;
                TH0 = reloadHi;
                TL0 = reloadLo;
                TR0 = 1;
                while(Key_P1_5 == 0);
                TR0 = 0;
            }
        } else if (Key_P1_6 == 0) {
            delay_ms(10);
            if (Key_P1_6 == 0) {
                TR0 = 0;
                reloadHi = FreqTable[6] >> 8;
                reloadLo = FreqTable[6] & 0xFF;
                TH0 = reloadHi;
                TL0 = reloadLo;
                TR0 = 1;
                while(Key_P1_6 == 0);
                TR0 = 0;
            }
        } else {
            TR0 = 0; // 确保没有按键按下时，定时器是关闭的
            Sounder = 0; // 蜂鸣器不响
        }
    }
}

// 定时器0初始化
void Timer0_Init() {
    TMOD &= 0xF0; // 清空T0控制位
    TMOD |= 0x01; // 设置T0为16位定时器模式
    ET0 = 1;      // 允许T0中断
    TR0 = 0;      // 先关闭定时器
}

// 定时器0中断服务程序
void Timer0_ISR() interrupt 1 {
    TH0 = reloadHi;
    TL0 = reloadLo;
    Sounder = ~Sounder; // 翻转蜂鸣器IO口电平
}

// 简单的延时函数，用于按键消抖
void delay_ms(unsigned int ms) {
    unsigned int i, j;
    for (i = 0; i < ms; i++) {
        for (j = 0; j < 120; j++);
    }
}
