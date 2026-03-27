#include <reg51.h>
#include <intrins.h>

#define uchar unsigned char
#define uint unsigned int


sbit DS1302_SCLK = P3^6;
sbit DS1302_IO = P3^7;
sbit DS1302_RST = P3^5;

sbit LM1602_EN = P2^2;
sbit LM1602_RW = P2^1;
sbit LM1602_RS = P2^0;

sbit ACC_7 = ACC^7;
sbit ACC_0 = ACC^0;


uchar second, minute, hour, week, day, month, year;
uchar table[] = "0123456789";
uchar table1[] = "Time: ";
uchar table2[] = "Date: ";


// 设置初始时间: 秒, 分, 时, 日, 月, 星期, 年 (BCD码)
// 设置为: 2025年12月18日 19:05:00 星期四
uchar t1302[] = {0x00, 0x05, 0x19, 0x18, 0x12, 0x04, 0x25}; 
// 对应: 00秒, 05分, 19时, 18日, 12月, 星期4, 25年


// ????
void delay(uint x) {
    uint i;
    for(i=x; i>0; i--);
}

// --- DS1302 ???? ---

// ?????? DS1302
void write_ds1302(uchar addr, uchar dat) {
    uchar i;
    DS1302_RST = 0;
    _nop_(); // ????????nop,??????,??????????
    DS1302_SCLK = 0;
    DS1302_RST = 1;
    
    // ????
    ACC = addr;
    for(i=8; i>0; i--) {
        DS1302_IO = ACC_0;
        DS1302_SCLK = 1;
        DS1302_SCLK = 0;
        ACC = ACC >> 1;
    }
    
    // ????
    ACC = dat;
    for(i=8; i>0; i--) {
        DS1302_IO = ACC_0;
        DS1302_SCLK = 1;
        DS1302_SCLK = 0;
        ACC = ACC >> 1;
    }
    DS1302_RST = 0;
}

// ? DS1302 ?????
uchar read_ds1302(uchar addr) {
    uchar i;
    DS1302_RST = 0;
    DS1302_SCLK = 0;
    DS1302_RST = 1;
    
    // ????
    ACC = addr;
    for(i=8; i>0; i--) {
        DS1302_IO = ACC_0;
        DS1302_SCLK = 1;
        DS1302_SCLK = 0;
        ACC = ACC >> 1;
    }
    
    // ????
    _nop_();
    for(i=8; i>0; i--) {
        ACC = ACC >> 1;
        if(DS1302_IO) ACC_7 = 1; else ACC_7 = 0; // ????
        DS1302_SCLK = 1;
        DS1302_SCLK = 0; // ?????? ??????????
    }
    DS1302_RST = 0;
    return ACC;
}

// ??????
void read_1302time() {
    second = read_ds1302(0x81);
    minute = read_ds1302(0x83);
    hour = read_ds1302(0x85);
    week = read_ds1302(0x8b); // ??:?????0x8b???? ????
    // ????: 
    // day = read_ds1302(0x87); // ?
    // month = read_ds1302(0x89); // ?
    // year = read_ds1302(0x8d); // ?
    // ??:??????????????????,?????Image 2???:
    
    // Image 2 ??????:
    // second = read_ds1302(0x81);
    // minute = read_ds1302(0x83);
    // hour = read_ds1302(0x85);
    // week = read_ds1302(0x8b); // ????????? week? ??? day? 
    // ?? 0x87??, 0x89??, 0x8B???, 0x8D??
    // ????Image 2?????:
    // week = read_ds1302(0x8b);
    // month = read_ds1302(0x89);
    // day = read_ds1302(0x87); // ?????????,???DS1302???:
    // 0x81 sec, 0x83 min, 0x85 hr, 0x87 date(?), 0x89 month, 0x8B day(?), 0x8D year
    
    // ????????:
    second = read_ds1302(0x81);
    minute = read_ds1302(0x83);
    hour = read_ds1302(0x85);
    // week = read_ds1302(0x8b); // ?????? week
    month = read_ds1302(0x89);
    day = read_ds1302(0x87); // ??:?????????? day
    year = read_ds1302(0x8d);
}

// --- LCD1602 ???? ---

// ???
void write_1602com(uchar com) {
    LM1602_RS = 0;
    LM1602_RW = 0;
    LM1602_EN = 1;
    P0 = com; // ?????? P0
    delay(100);
    LM1602_EN = 0;
}

// ???
void write_1602dat(uchar dat) {
    LM1602_RS = 1;
    LM1602_RW = 0;
    LM1602_EN = 1;
    P0 = dat;
    delay(100);
    LM1602_EN = 0; // ????????
}

// --- ????? ---

void init_1302() {
    uchar i;
    write_ds1302(0x8e, 0x00); // ?????
    // ????????
    for(i=0; i<7; i++) {
        write_ds1302(0x80+2*i, t1302[i]); 
    }
    write_ds1302(0x8e, 0x80); // ?????
}

void init_1602() {
    write_1602com(0x38); // ??16*2??,5*7??
    write_1602com(0x0c); // ???,?????
    write_1602com(0x06); // ???1,????
}

// --- ???? ---

void display1602(void) {
    uchar i;
    
    // ?1???:Time
    write_1602com(0x80);
    for(i=0; i<6; i++) { // "Time: " ???6
        write_1602dat(table1[i]);
    }
    
    // ?????????
    write_1602dat(table[hour/16]);
    write_1602dat(table[hour%16]);
    write_1602dat(':');
    write_1602dat(table[minute/16]);
    write_1602dat(table[minute%16]);
    write_1602dat(':');
    write_1602dat(table[second/16]);
    write_1602dat(table[second%16]);

    // ?2???:Date
    write_1602com(0x80+0x40);
    for(i=0; i<6; i++) { // "Date: " ???6
        write_1602dat(table2[i]);
    }
    
    // ?????????
    // ??:??????????? (Image 4)
    write_1602dat(table[year/16]);
    write_1602dat(table[year%16]);
    write_1602dat('-');
    write_1602dat(table[month/16]);
    write_1602dat(table[month%16]);
    write_1602dat('-');
    write_1602dat(table[day/16]); // ??????? day
    write_1602dat(table[day%16]);
}

// 添加滚动显示星期的功能
void display_week_scroll(void) {
    uchar i, j;
    uchar week_table[7][4] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};

    for (j = 0; j < 3; j++) { // 滚动显示3次
        write_1602com(0x80 + 0x4A); // 设置显示位置（第二行右侧）
        for (i = 0; i < 3; i++) {
            write_1602dat(week_table[week][i]);
        }
        delay(50000); // 延迟一段时间，模拟滚动效果
        write_1602com(0x80 + 0x4A); // 清除显示位置
        for (i = 0; i < 3; i++) {
            write_1602dat(' ');
        }
        delay(50000); // 延迟一段时间，清除后再显示
    }
}

int main(void) {
    init_1302();
    init_1602();
    while(1) {
        read_1302time();
        display1602();
        display_week_scroll(); // 调用滚动显示星期功能
    }
}