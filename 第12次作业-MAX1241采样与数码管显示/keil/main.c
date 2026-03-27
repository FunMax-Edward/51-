#include <REG51.H>

// --- 硬件引脚定义 (保持不变) ---
sbit AD_LCS  = P1^2; // 片选
sbit AD_SCLK = P1^1; // 时钟
sbit AD_DOUT = P1^0; // 数据输出

// --- 数码管段码表 (共阴极 0-9) ---
// 0, 1, 2, 3, 4, 5, 6, 7, 8, 9
unsigned char code SegmentMap[] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};

// --- 全局变量 ---
unsigned char DisplayBuffer[4] = {0, 0, 0, 0}; // 显存数组，存放4个位要显示的数字
unsigned char ScanIndex = 0; // 当前扫描到第几位

// --- 函数声明 ---
void Init_Timer0();
unsigned int Read_MAX1241();
void Update_Display_Buffer(unsigned int val);
void DelayShort();

void main() {
    unsigned int adc_value = 0;

    Init_Timer0(); // 开启定时器中断扫描
    
    // 开机先拉高片选，复位ADC接口
    AD_LCS = 1;
    AD_SCLK = 0;

    while (1) {
        // 1. 读取 ADC 值 (范围 0 - 4095)
        adc_value = Read_MAX1241();
        
        // 2. 将数值转换为数码管能显示的格式
        Update_Display_Buffer(adc_value);
        
        // 3. 适当延时，不用读太快，人眼反应不过来
        // 注意：这里的延时完全不会影响数码管显示，因为显示是在中断里跑的
        {
            unsigned int i;
            for(i=0; i<20000; i++); 
        }
    }
}

// --- 定时器0中断服务函数：负责数码管动态扫描 ---
// 每隔约 2ms 自动触发一次
void Timer0_ISR() interrupt 1 {
    // 重装初值 (12MHz晶振下约2ms)
    TH0 = (65536 - 2000) / 256;
    TL0 = (65536 - 2000) % 256;

    // 1. 消隐 (防止上一位的鬼影)
    P2 = P2 | 0x0F; // 假设低4位控制位选，先全部置1关闭
    P0 = 0x00;      // 段码清零

    // 2. 发送段码 (你要显示的数字)
    P0 = SegmentMap[DisplayBuffer[ScanIndex]];

    // 3. 发送位选 (选择哪一位亮)
    // 根据你的原代码：pos = 0xf7 (1111 0111) -> 第0位
    // P2口低4位控制位选
    switch(ScanIndex) {
        case 0: P2 = (P2 & 0xF0) | 0x07; break; // 1111 0111 (最低位)
        case 1: P2 = (P2 & 0xF0) | 0x0B; break; // 1111 1011
        case 2: P2 = (P2 & 0xF0) | 0x0D; break; // 1111 1101
        case 3: P2 = (P2 & 0xF0) | 0x0E; break; // 1111 1110 (最高位)
    }

    // 4. 索引滚动
    ScanIndex++;
    if (ScanIndex >= 4) {
        ScanIndex = 0;
    }
}

// --- 数据处理函数 ---
void Update_Display_Buffer(unsigned int val) {
    // 限制最大显示 4095 (12位ADC极限)
    if (val > 4095) val = 4095;

    // 分离千、百、十、个位
    // 注意：ScanIndex 0 对应最右边还是最左边取决于你的硬件
    // 假设 Buffer[0] 是最右边(个位)
    DisplayBuffer[0] = val % 10;
    DisplayBuffer[1] = (val / 10) % 10;
    DisplayBuffer[2] = (val / 100) % 10;
    DisplayBuffer[3] = (val / 1000) % 10;
}

// --- MAX1241 驱动函数 ---
unsigned int Read_MAX1241() {
    unsigned int result = 0;
    unsigned char i;

    // 1. 启动转换
    AD_LCS = 0; 
    
    // 2. 等待转换完成 
    // MAX1241转换结束时，DOUT会被拉高 (Wait for high)
    // 加一个简单的超时防止死机
    i = 0;
    while (AD_DOUT == 0) {
        i++;
        if(i > 200) break; // 超时跳出
    }

    // 3. 读取 12 位数据
    for (i = 0; i < 12; i++) {
        AD_SCLK = 1; 
        DelayShort(); 
        AD_SCLK = 0;
        
        result <<= 1; // 先移位
        if (AD_DOUT) {
            result |= 0x01; // 再读入
        }
    }

    // 4. 结束读取
    AD_LCS = 1;
    return result;
}

// --- 初始化定时器0 ---
void Init_Timer0() {
    TMOD &= 0xF0; // 清除T0模式
    TMOD |= 0x01; // 设置T0为模式1 (16位定时器)
    TH0 = (65536 - 2000) / 256; // 设置初值
    TL0 = (65536 - 2000) % 256;
    ET0 = 1; // 开启定时器0中断
    EA  = 1; // 开启总中断
    TR0 = 1; // 启动定时器
}

// --- 短延时 ---
void DelayShort() {
    _nop_(); _nop_(); // 需要包含 intrins.h，或者直接空循环
}