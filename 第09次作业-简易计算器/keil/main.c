#include <reg52.h>  
#include <intrins.h>

#define NOP    _nop_()
#define noACK 0
#define ACK 1
#define uint unsigned int
#define uchar unsigned char

//简单定义一下long的范围
#ifndef LONG_MAX
#define LONG_MAX 2147483647L
#endif
#ifndef LONG_MIN
#define LONG_MIN (-2147483647L - 1)
#endif

//提前声明一下下面要用的几个函数
void wreg_1602(unsigned char com);
void wdata_1602(unsigned char dat);
void lcd_pos(unsigned char pos);

//LCD控制引脚
sbit E=P3^0; 
sbit RW=P3^1; 
sbit RS=P3^2; 
sbit bflag=P2^7;  //忙标志

//按键对应表，按列存的
unsigned char code KeyTable[4][4] = {
    {'7', '4', '1', 'C'},
    {'8', '5', '2', '0'},
    {'9', '6', '3', '='},
    {'/', '*', '-', '+'}
}; 

//—— 显示相关的小工具 ——
static unsigned char expr[16];     //第一行表达式缓存
static unsigned char expr_pos = 0; //当前光标位置(0~15)

//清一行，line=0第一行，1第二行
void lcd_clear_line(unsigned char line)
{
   unsigned char i;
   unsigned char base = (line == 0) ? 0x00 : 0x40;
   lcd_pos(base);
   for(i=0;i<16;i++) wdata_1602(' ');
   lcd_pos(base);
}

//表达式缓冲复位
void expr_reset(void)
{
   unsigned char i;
   expr_pos = 0;
   for(i=0;i<16;i++) expr[i]=0;
   lcd_clear_line(0);
   lcd_pos(0x00);
}

//往第一行追加一个字符(不滚动)
void expr_append(unsigned char ch)
{
   if(expr_pos < 16) {
      expr[expr_pos] = ch;
      lcd_pos(0x00 + expr_pos);
      wdata_1602(ch);
      expr_pos++;
   }
}

//第一行退格一个字符
void expr_backspace(void)
{
   if(expr_pos > 0) {
      expr_pos--;
      expr[expr_pos] = 0;
      lcd_pos(0x00 + expr_pos);
      wdata_1602(' ');
      lcd_pos(0x00 + expr_pos);
   }
}

//显示错误到第二行
void show_err(void)
{
   lcd_clear_line(1);
   lcd_pos(0x40);
   wdata_1602('E'); wdata_1602('R'); wdata_1602('R');
}

//安全绝对值(尽量避免LONG_MIN翻转问题)
long labs_long(long x)
{
   if(x >= 0) return x;
   if(x == LONG_MIN) return LONG_MAX; //保守处理
   return -x;
}

//带错误检测的计算: 返回1表示成功,0表示错误(溢出/除0)
unsigned char safe_calculate(long num1, long num2, unsigned char op, long *out)
{
   long a,b;
   switch(op) {
      case '+':
         if( (num2 > 0 && num1 > LONG_MAX - num2) ||
             (num2 < 0 && num1 < LONG_MIN - num2) ) return 0;
         *out = num1 + num2; return 1;
      case '-':
         if( (num2 < 0 && num1 > LONG_MAX + num2) ||
             (num2 > 0 && num1 < LONG_MIN + num2) ) return 0;
         *out = num1 - num2; return 1;
      case '*':
         if(num1 == 0 || num2 == 0) { *out = 0; return 1; }
         if(num1 == LONG_MIN && num2 == -1) return 0; //特殊溢出
         if(num2 == LONG_MIN && num1 == -1) return 0;
         a = labs_long(num1); b = labs_long(num2);
         if(b != 0 && a > (LONG_MAX / b)) return 0; //可能溢出
         *out = num1 * num2; return 1;
      case '/':
         if(num2 == 0) return 0; //除零
         if(num1 == LONG_MIN && num2 == -1) return 0; //溢出
         *out = num1 / num2; return 1;
      default:
         return 0;
   }
}

//检测LCD忙不忙
void busy_1602() 
{  
   do
   {
    P2=0xff;
    RS=0; 
    RW=1;
    E=0;
    _nop_();
    E=1;
   }while(bflag); 
}

//写命令
void wreg_1602(unsigned char com) 
{
   busy_1602();
   RS=0; 
   RW=0;
   E=1;
   P2=com; 
   E=0;
}

//写数据
void wdata_1602(unsigned char dat) 
{
   busy_1602();
   RS=1; 
   RW=0;
   E=1;
   P2=dat; 
   E=0;
}

//设置光标位置
void lcd_pos(unsigned char pos) 
{
   wreg_1602(pos | 0x80); 
}

//LCD初始化
void init_1602() 
{
   wreg_1602(0x38); 
   wreg_1602(0x08); 
   wreg_1602(0x06); 
   wreg_1602(0x01); 
   wreg_1602(0x0c); 
}

//延时函数
void delay_ms(unsigned int ms)
{
   unsigned int i, j;
   for(i = 0; i < ms; i++)
      for(j = 0; j < 120; j++);
}

//把字符串转成数字
long str_to_num(unsigned char *str, unsigned char len)
{  //把字符串转成数字(支持前面有-号)
   long result = 0;
   unsigned char i = 0;
   unsigned char neg = 0;
   if(len > 0 && str[0] == '-') { //如果第一个是-
      neg = 1;
      i = 1; //从后面开始处理数字
   }
   for(; i < len; i++) {
      if(str[i] >= '0' && str[i] <= '9') {
         result = result * 10 + (str[i] - '0');
      }
   }
   if(neg) result = -result;
   return result;
}

//把数字转成字符串，方便显示
void num_to_str(long num, unsigned char *str)
{
   unsigned char i = 0, j;
   unsigned char temp[12];
   long n = num;
   
   if(n < 0)  //负数的话加个负号
   {
      str[i++] = '-';
      n = -n;
   }
   
   if(n == 0)
   {
      str[i++] = '0';
   }
   else
   {
      j = 0;
      while(n > 0)
      {
         temp[j++] = (n % 10) + '0';
         n /= 10;
      }
      while(j > 0)
      {
         str[i++] = temp[--j];
      }
   }
   str[i] = '\0';
}

void display_str(unsigned char *str)
{
   unsigned char i = 0;
   wreg_1602(0x01); //先清屏
   lcd_pos(0x00);
   while(str[i] != '\0' && i < 16) {
      wdata_1602(str[i]);
      i++;
   }
}

//扫描键盘
unsigned char KeyScan(void)
{
   unsigned char row, col, key_value;
   
   P1 = 0x0F;  //先给列高电平
   if((P1 & 0x0F) != 0x0F)  //有按键按下
   {
      delay_ms(10);  //简单消抖
      if((P1 & 0x0F) != 0x0F)
      {
         //逐列扫描
         P1 = 0xEF;  //第1列
         if((P1 & 0x0F) != 0x0F)
         {
            row = 0;
            key_value = P1 & 0x0F;
         }
         else
         {
            P1 = 0xDF;  //第2列
            if((P1 & 0x0F) != 0x0F)
            {
               row = 1;
               key_value = P1 & 0x0F;
            }
            else
            {
               P1 = 0xBF;  //第3列
               if((P1 & 0x0F) != 0x0F)
               {
                  row = 2;
                  key_value = P1 & 0x0F;
               }
               else
               {
                  P1 = 0x7F;  //第4列
                  if((P1 & 0x0F) != 0x0F)
                  {
                     row = 3;
                     key_value = P1 & 0x0F;
                  }
                  else
                     return 0;
               }
            }
         }
         
         while((P1 & 0x0F) != 0x0F);  //等按键松开
         
         //判断是哪一行
         if(key_value == 0x0E)
            col = 0;
         else if(key_value == 0x0D)
            col = 1;
         else if(key_value == 0x0B)
            col = 2;
         else if(key_value == 0x07)
            col = 3;
         else
            return 0;
            
         return KeyTable[row][col];
      }
   }
   return 0;
}

void main(void)
{
   unsigned char key;
   unsigned char input[16];  //临时输入缓存
   unsigned char input_pos = 0;
   unsigned char display_buf[16];
   long num1 = 0;
   long num2;
   long temp_result;
   unsigned char operator = 0;
   unsigned char state = 0;   //0输入首个数 1输入第二个 2显示结果
   unsigned char i;

   init_1602();
   wreg_1602(0x01);
   expr_reset();
   lcd_clear_line(1);
   for(i=0;i<16;i++) input[i]=0;

   while(1)
   {
      key = KeyScan();
      if(key == 0)
      {
         continue;
      }

      //清除键
      if(key == 'C')
      {
         if(input_pos > 0) {
            input_pos--;
            input[input_pos] = 0;
            expr_backspace();
         } else {
            wreg_1602(0x01);
            expr_reset();
            lcd_clear_line(1);
            state = 0;
            num1 = 0;
            operator = 0;
            for(i=0;i<16;i++) input[i]=0;
         }
         delay_ms(150);
         continue;
      }

      //数字键
      if(key >= '0' && key <= '9')
      {
         if(input_pos < 16)
         {
            input[input_pos++] = key;
            expr_append(key);
         }
      }
      //运算符
      else if(key == '+' || key == '-' || key == '*' || key == '/')
      {
         if(state == 0)
         {
            if(key == '-' && input_pos == 0)
            {
               input[input_pos++] = '-';
               expr_append('-');
            }
            else if(input_pos > 0)
            {
               num1 = str_to_num(input, input_pos);
               operator = key;
               state = 1;
               expr_append(key);
               for(i=0;i<16;i++) input[i]=0;
               input_pos = 0;
            }
         }
         else if(state == 1)
         {
            if(key == '-' && input_pos == 0)
            {
               input[input_pos++] = '-';
               expr_append('-');
            }
            else if(input_pos > 0)
            {
               num2 = str_to_num(input, input_pos);
               if(safe_calculate(num1, num2, operator, &temp_result))
               {
                  num1 = temp_result;
                  operator = key;
                  lcd_clear_line(1);
                  num_to_str(num1, display_buf);
                  lcd_pos(0x40);
                  for(i=0; display_buf[i] != '\0' && i < 16; i++)
                     wdata_1602(display_buf[i]);

                  expr_reset();
                  for(i=0; display_buf[i] != '\0' && i < 16; i++)
                     expr_append(display_buf[i]);
                  expr_append(operator);

                  for(i=0;i<16;i++) input[i]=0;
                  input_pos = 0;
               }
               else
               {
                  show_err();
                  state = 0;
                  num1 = 0;
                  operator = 0;
                  for(i=0;i<16;i++) input[i]=0;
                  input_pos = 0;
                  expr_reset();
               }
            }
         }
         else if(state == 2)
         {
            operator = key;
            state = 1;
            expr_reset();
            num_to_str(num1, display_buf);
            for(i=0; display_buf[i] != '\0' && i < 16; i++)
               expr_append(display_buf[i]);
            expr_append(operator);
            for(i=0;i<16;i++) input[i]=0;
            input_pos = 0;
         }
      }
      //等于键
      else if(key == '=')
      {
         if(state == 1 && input_pos > 0)
         {
            num2 = str_to_num(input, input_pos);
            if(safe_calculate(num1, num2, operator, &temp_result))
            {
               num1 = temp_result;
               state = 2;
               operator = 0;
               lcd_clear_line(1);
               num_to_str(num1, display_buf);
               lcd_pos(0x40);
               for(i=0; display_buf[i] != '\0' && i < 16; i++)
                  wdata_1602(display_buf[i]);

               expr_reset();
               for(i=0; display_buf[i] != '\0' && i < 16; i++)
                  expr_append(display_buf[i]);

               for(i=0;i<16;i++) input[i]=0;
               input_pos = 0;
            }
            else
            {
               show_err();
               state = 0;
               num1 = 0;
               operator = 0;
               for(i=0;i<16;i++) input[i]=0;
               input_pos = 0;
               expr_reset();
            }
         }
      }

      delay_ms(180);
   }
}
