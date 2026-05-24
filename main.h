#include <16F877A.h>
#device ADC=10
#fuses HS, NOWDT, NOPROTECT, NOLVP
#use delay(crystal=20MHz)

               
#define IINPUT                        0
#define OUTPUT                        1
#define INPUT_PULLUP                  2
#define LOW                           0
#define HIGH                          1




#define int8_t                        char
#define int16_t                       int16 long
#define int32_t                       int32 long long
#define uint8_t                       unsigned int8_t
#define uint16_t                      unsigned int16_t
#define uint32_t                      unsigned int32_t
#define bool                          int1

#define delay                         delay_ms
#define delayMicroseconds             delay_us

#define digitalWrite(i, status)    output_bit(i, status)
#define digitalRead(i)              input(dera[i])
#define pulseIn(char alfa, bool s)           int8 read_adc(int8 mode);

void setup();
void loop();
void lcd_init();
void lcd_command(unsigned int8_t cmd);
void lcd_pulse(uint8_t data);
void start();
void stop();
void write(uint8_t data);
void lcd_print( char* str);
void initADC();
float analogRead(int pin);
void main(){setup();while (TRUE){loop();}}



#define analogReadMode initADC


void pinMode(int16 pin,int state){
int16 bit;
   if(pin>=PIN_A0 && pin<=PIN_A5){
   bit = get_tris_a();
    if(state==1){
      bit |=(1<<(pin-PIN_A0));
    }else{
      bit &= ~(1<<(pin-PIN_A0));
    }
    set_tris_a(bit);
   }
int16 bat;
   if(pin>=PIN_B0 && pin<=PIN_B7){
   bat = get_tris_b();
   if(state==1){
      bat |=(1<<(pin-PIN_B0));
   }else{
      bat &= ~(1<<(pin-PIN_B0));
   }
   set_tris_b(bat);
   }
int16 bet;
   if(pin>=PIN_C0 && pin<=PIN_C7){
   bet = get_tris_c();
   if(state==1){
      bet |=(1<<(pin-PIN_C0));
   }else{
      bet &= ~(1<<(pin-PIN_C0));
   }
   set_tris_c(bet);
   }
 int16 bit1;
   if(pin>=PIN_D0 && pin<=PIN_D5){
   bit1 = get_tris_d();
    if(state==1){
      bit1 |=(1<<(pin-PIN_D0));
    }else{
      bit1 &= ~(1<<(pin-PIN_D0));
    }
    set_tris_d(bit1);
   }

}







