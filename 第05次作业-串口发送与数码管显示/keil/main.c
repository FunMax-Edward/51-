#include <reg51.h>

sbit button = P1^0;

#define SEG_PORT P2
#define COMMON_ANODE 1

sbit DIGIT0 = P3^2;
sbit DIGIT1 = P3^3;
sbit DIGIT2 = P3^4;
sbit DIGIT3 = P3^5;

#if COMMON_ANODE
static unsigned char code SEG_TABLE[] = {0xC0, 0xF9, 0xA4, 0xB0, 0x99, 0x92, 0x82, 0xF8, 0x80, 0x90};
#define SEGMENT_BLANK 0xFF
#else
static unsigned char code SEG_TABLE[] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
#define SEGMENT_BLANK 0x00
#endif

static unsigned char display_buffer[4] = {SEGMENT_BLANK, SEGMENT_BLANK, SEGMENT_BLANK, SEGMENT_BLANK};
static unsigned char current_digit = 0;
static unsigned char send_value = 0;
static bit last_button_state = 1;

void Serial_Init(void)
{
    TMOD = 0x20;
    TH1 = 0xFD;
    SCON = 0x50;
    TR1 = 1;
}

static unsigned char EncodeDigit(unsigned char digit)
{
    return SEG_TABLE[digit % 10];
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
        display_buffer[3] = EncodeDigit(0);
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

static void RefreshDisplayStep(void)
{
    unsigned char hold;

    SEG_PORT = display_buffer[current_digit];

    DIGIT0 = 0;
    DIGIT1 = 0;
    DIGIT2 = 0;
    DIGIT3 = 0;

    switch(current_digit)
    {
        case 0: DIGIT0 = 1; break;
        case 1: DIGIT1 = 1; break;
        case 2: DIGIT2 = 1; break;
        default: DIGIT3 = 1; break;
    }

    for(hold = 0; hold < 80; hold++);

    DIGIT0 = 0;
    DIGIT1 = 0;
    DIGIT2 = 0;
    DIGIT3 = 0;

    current_digit++;
    if(current_digit >= 4)
    {
        current_digit = 0;
    }
}

static void MaintainDisplay(unsigned int cycles)
{
    unsigned int i;
    for(i = 0; i < cycles; i++)
    {
        RefreshDisplayStep();
    }
}

void Delay(unsigned int ms)
{
    unsigned int i;
    for(i = 0; i < ms; i++)
    {
        MaintainDisplay(40);
    }
}

void Send_Data(void)
{
    SBUF = send_value;
    while(TI == 0)
    {
        RefreshDisplayStep();
    }
    TI = 0;
}

void main(void)
{
    Serial_Init();
    UpdateDisplayBuffer(send_value);
    Send_Data();

    while(1)
    {
        RefreshDisplayStep();

        if(last_button_state == 1 && button == 0)
        {
            Delay(20);
            if(button == 0)
            {
                send_value++;
                UpdateDisplayBuffer(send_value);
                Send_Data();

                while(button == 0)
                {
                    RefreshDisplayStep();
                }
            }
        }

        last_button_state = button;
    }
}