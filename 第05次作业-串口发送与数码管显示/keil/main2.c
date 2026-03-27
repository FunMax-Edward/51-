#include <reg51.h>

volatile unsigned char received_data = 0;
volatile unsigned char inverted_data = 0;
volatile unsigned char display_data = 0;
volatile bit data_ready = 0;
sbit LCD_RS = P2^0;
sbit LCD_EN = P2^1;
#define LCD_DATA P0

void Serial_Init()
{
    TMOD = 0x20;
    TH1 = 0xFD;
    SCON = 0x50;
    TR1 = 1;
    ES = 1;
    EA = 1;
}
#define COMMON_ANODE 1
#define DISPLAY_INVERTED 1

static unsigned char code SEG_TABLE_CA[] = {0xC0, 0xF9, 0xA4, 0xB0, 0x99, 0x92, 0x82, 0xF8, 0x80, 0x90};

#if COMMON_ANODE
#define SEGMENT_BLANK 0xFF
#define DIGITS_OFF_VALUE 0x00
static unsigned char code DIGIT_OUTPUT[4] = {0x01, 0x02, 0x04, 0x08};
#else
#define SEGMENT_BLANK 0x00
#define DIGITS_OFF_VALUE 0x0F
static unsigned char code DIGIT_OUTPUT[4] = {0x0E, 0x0D, 0x0B, 0x07};
#endif

static unsigned char display_buffer[4] = {SEGMENT_BLANK, SEGMENT_BLANK, SEGMENT_BLANK, SEGMENT_BLANK};

static unsigned char RemapSegmentBits(unsigned char pattern)
{
    unsigned char result = 0;

    if(pattern & 0x01) result |= 0x80;
    if(pattern & 0x02) result |= 0x40;
    if(pattern & 0x04) result |= 0x20;
    if(pattern & 0x08) result |= 0x10;
    if(pattern & 0x10) result |= 0x08;
    if(pattern & 0x20) result |= 0x04;
    if(pattern & 0x40) result |= 0x02;
    if(pattern & 0x80) result |= 0x01;

    return result;
}

static unsigned char EncodeDigit(unsigned char digit)
{
    unsigned char pattern = RemapSegmentBits(SEG_TABLE_CA[digit % 10]);
#if COMMON_ANODE
    return pattern;
#else
    return (unsigned char)(~pattern);
#endif
}

static void UpdateDisplayBuffer(unsigned int value)
{
    signed char pos;

    for(pos = 0; pos < 4; pos++)
    {
        display_buffer[(unsigned char)pos] = SEGMENT_BLANK;
    }

    if(value == 0)
    {
        for(pos = 1; pos < 4; pos++)
        {
            display_buffer[(unsigned char)pos] = EncodeDigit(0);
        }
        return;
    }

    pos = 3;
    while(value > 0 && pos >= 0)
    {
        unsigned char digit = value % 10;
        display_buffer[(unsigned char)pos] = EncodeDigit(digit);
        value /= 10;
        pos--;
    }
}

void Delay(unsigned int ms)
{
    unsigned int i, j;
    for(i = 0; i < ms; i++)
        for(j = 0; j < 120; j++);
}

static void RefreshDisplay()
{
    unsigned char i;

    for(i = 0; i < 4; i++)
    {
        P2 = display_buffer[i];
        P1 = (P1 & 0xF0) | DIGIT_OUTPUT[i];
        Delay(1);
        P1 = (P1 & 0xF0) | DIGITS_OFF_VALUE;
    }
}

void LCD_Delay()
{
	unsigned char i;
	for(i = 0; i < 250; i++);
}

void LCD_WriteCmd(unsigned char cmd)
{
    LCD_RS = 0;
	LCD_DATA = cmd;
	LCD_EN = 1;
	LCD_Delay();
	LCD_EN = 0;
	LCD_Delay();
}

void LCD_WriteData(unsigned char dat)
{
    LCD_RS = 1;
	LCD_DATA = dat;
	LCD_EN = 1;
	LCD_Delay();
	LCD_EN = 0;
	LCD_Delay();
}

void LCD_Init()
{
	Delay(15);
    LCD_WriteCmd(0x38);
    LCD_WriteCmd(0x0c);
    LCD_WriteCmd(0x06);
    LCD_WriteCmd(0x01);
	Delay(2);
}

void LCD_ShowString(unsigned char line, unsigned char column, char *string)
{
	unsigned char i;
	if(line == 1)
        LCD_WriteCmd(0x80 + column - 1);
	else if(line == 2)
        LCD_WriteCmd(0xc0 + column - 1);
	
	for(i = 0; string[i] != '\0'; i++)
	{
		LCD_WriteData(string[i]);
	}
}

void LCD_ShowNum(unsigned char line, unsigned char column, unsigned int number, unsigned char length)
{
	unsigned char i;
	unsigned char temp[16];
	
	if(line == 1)
		LCD_WriteCmd(0x80 + column - 1);
	else if(line == 2)
		LCD_WriteCmd(0xc0 + column - 1);
		
	for(i = 0; i < length; i++)
	{
		temp[length - 1 - i] = number % 10 + '0';
		number /= 10;
	}
	
	for(i = 0; i < length; i++)
	{
		LCD_WriteData(temp[i]);
	}
}

void Serial_ISR() interrupt 4
{
    if(RI) {
        RI = 0;
        received_data = SBUF;
        inverted_data = ~received_data;
        #if DISPLAY_INVERTED
        display_data = inverted_data;
        #else
        display_data = received_data;
        #endif
        data_ready = 1;
    }
}

void main()
{
    Serial_Init();
    UpdateDisplayBuffer(display_data);
    while(1)
    {
        if(data_ready)
        {
            data_ready = 0;
            UpdateDisplayBuffer(display_data);
        }

        RefreshDisplay();
    }
}
