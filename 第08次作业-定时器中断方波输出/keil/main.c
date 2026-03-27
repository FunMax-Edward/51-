#include <reg51.h> 

sbit P2_1 = P2^1; 

void Timer0_ISR(void) interrupt 1
{
    P2_1 = ~P2_1;  
}

void main(void)
{
    P0 = 0xFF; 
    P1 = 0x00; 

    TMOD = 0x02; 

    TH0 = 0xA4;  
    TL0 = 0xA4;  
    
    EA  = 1;     
    ET0 = 1;     

    TR0 = 1;     

    while (1) 
    {
        P1 = P0; 
    }
}