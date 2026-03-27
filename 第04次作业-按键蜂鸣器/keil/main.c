#include <reg51.h>

sbit KEY_UPPER = P1^0;
sbit KEY_LOWER = P1^2;
sbit BUZZER    = P2^4;


void delay_debounce(void) {
    unsigned int i;
    for (i = 0; i < 2000; i++);
}

void main() {

    BUZZER = 0;

    while(1) { 
        if (KEY_UPPER == 0) {
            delay_debounce(); 
            if (KEY_UPPER == 0) { 
                BUZZER = 1;    
                P2 = (P2 & 0xF0) | 0x09; 
            }
        }
        else if (KEY_LOWER == 0) {
            delay_debounce(); 
            if (KEY_LOWER == 0) { 
                BUZZER = 1;       
                P2 = (P2 & 0xF0) | 0x00; 
            }
        }
        else {
            BUZZER = 0; 
        }
    }
}