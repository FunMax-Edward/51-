#include <reg51.h>

sbit P1_5 = P1^5;

void Timer0_Delay_25ms();

void main() {
    TMOD = 0x01; 
    
    while(1) {
       
        P1_5 = 1;
        Timer0_Delay_25ms();
        
     
        P1_5 = 0;
        Timer0_Delay_25ms(); 
        Timer0_Delay_25ms(); 
        Timer0_Delay_25ms(); 
    }
}


void Timer0_Delay_25ms() {
    TH0 = 0xA6; 
    TL0 = 0x0F;
    TR0 = 1;       
    while (TF0 == 0); 
    TR0 = 0;       
    TF0 = 0;      
}