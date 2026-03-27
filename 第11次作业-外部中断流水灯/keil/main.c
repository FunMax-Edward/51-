#include <reg51.h>
unsigned char delay_par=0x8;
unsigned char light_code=0xf7;
void delay(void){	
		unsigned char i=5; 
	  if(i>=0)i--;
}
void main(){
		TCON=0x01;	
		EA=1;
		EX0=1;	
		while(1);
		}

void INTO_srv(void)interrupt 0{

		P1=light_code;
	  delay();	
		P1=0xff;		
		delay_par--;		
		if(delay_par==0){		
				switch(light_code){
				case 0xf7:	light_code=0xfb;	break;	
				case 0xfb:	light_code=0xfd;	break;	
				case 0xfd:	light_code=0xfe;	break;	
				case 0xfe:	light_code=0xf7;	break;	
				default:	break;	
				}
delay_par=0x8;
}
		}