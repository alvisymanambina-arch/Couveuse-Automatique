#include <16F877A.h>
#device ADC=10

#fuses HS, NOWDT, NOPROTECT, NOLVP, NOBROWNOUT
#use delay(clock=20000000)

#define int8_t                         char
#define int16_t                        int16 long
#define int32_t                        int32 long long
#define uint8_t                        unsigned int8_t
#define uint16_t                       unsigned int16_t
#define uint32_t                       unsigned int32_t
#define bool                           int1

#define HIGH 1
#define LOW  0

#define OUTPUT 1
#define IINPUT 0

#define delayMicroseconds()         delay_us()
#define delay()                     delay_ms()

#define pinMode(pin, mode)         if(mode == OUTPUT) output_drive(pin); else output_float(pin)
#define digitalWrite(pin, state)   if(state == HIGH) output_high(pin); else output_low(pin)
#define digitalRead(pin)           input(pin)

// ======================================================
// PINS
// ======================================================

#define SERVO_PIN      PIN_B0
#define VENTILO        PIN_B1
#define LAMPE          PIN_B2
#define RANO           PIN_B3  
#define BUZZER         PIN_B4  
#define LED_ALERTE     PIN_B5  // Pin vaovao ho an'ny LED Alarme

// ======================================================
// SERVO
// ======================================================

#define SERVO_MIN_US   1000
#define SERVO_MAX_US   2000
#define SERVO_PERIOD   20000

// ======================================================
// COUVEUSE CONFIGURATION (CALIBRE FENO)
// ======================================================

// Hafanana tsara indrindra (Consigne) = 37.7°C
#define TEMP_CONSIGNE   37.7
#define TEMP_HYSTERESIS  0.2  // Jiro mirehitra amin'ny 37.5°C, maty amin'ny 37.7°C

// Hamandoana tsara indrindra (Consigne) = 48.0%
#define HUM_CONSIGNE    48.0
#define HUM_HYSTERESIS   3.0  // Rano mirehitra raha < 45%, maty raha mahatratra 48%
#define HUM_MAX_VENTILO 52.0  // Ventilo mitsoka raha mihoatra ny 52% ny hamandoana

// Fetra ho an'ny alarme fiarovana
#define ALERTE_TEMP_HAUTE 38.5
#define ALERTE_TEMP_BASSE  35.0

#include "LCDI2C.h"
#include "DHT22.h"

// ======================================================
// VARIABLES
// ======================================================

float tempC = 37.5;
float humidity = 50.0;

bool servo_side = 0;

#define EEPROM_TIME_ADDR   0
#define EEPROM_SIDE_ADDR   4

// ======================================================

void setup();
void loop();

void servo_write_us(int16 pulse_us);
void servo_write(int32 degrees); 
void servo_hold(int32 degrees, int16 ms); 

void update_display_and_dht(int32 seconds_left);

// ======================================================

void main(void)
{
   setup();

   while(TRUE)
   {
      loop();
   }
}

// ======================================================
// SETUP
// ======================================================

void setup()
{
   output_drive(SERVO_PIN);
   output_drive(VENTILO);
   output_drive(LAMPE);
   output_drive(RANO);
   output_drive(BUZZER);
   output_drive(LED_ALERTE);

   output_low(SERVO_PIN);
   output_low(VENTILO);
   output_low(LAMPE);
   output_low(RANO);
   output_low(BUZZER);
   output_low(LED_ALERTE);

   lcd_init();

   lcd_setcursor(0,0);
   char* c = "COUVEUSE AUTO";
   lcd_print(c);

   lcd_setcursor(1,0);
   char* s = "SYSTEM READY";
   lcd_print(s);

   delay_ms(3000);

   lcd_command(0x01);

   servo_side = read_eeprom(EEPROM_SIDE_ADDR);
   if(servo_side > 1) servo_side = 0; 

   servo_hold(90, 3000);
}

// ======================================================
// LOOP
// ======================================================

void loop()
{
   int32 i;
   int32 start_time = 0;
   int32 total_seconds = 28800; 

   update_display_and_dht(total_seconds);

   // ======================================
   // ROTATION OEUFS
   // ======================================

   lcd_command(0x01);

   if(servo_side == 0)
   {
      lcd_setcursor(0,0);
      char* d ="TURN LEFT";
      lcd_print(d);

      servo_hold(0, 4000);

      servo_side = 1;
   }
   else
   {
      lcd_setcursor(0,0);
      char* r = "TURN RIGHT";
      lcd_print(r);

      servo_hold(180, 4000);

      servo_side = 0;
   }

   write_eeprom(EEPROM_SIDE_ADDR, servo_side);
   delay_ms(2000);

   // ======================================
   // HAMAKIANA EEPROM
   // ======================================
   int8_t b3 = read_eeprom(EEPROM_TIME_ADDR);
   int8_t b2 = read_eeprom(EEPROM_TIME_ADDR+1);
   int8_t b1 = read_eeprom(EEPROM_TIME_ADDR+2);
   int8_t b0 = read_eeprom(EEPROM_TIME_ADDR+3);
   
   start_time = ((int32)b3 << 24) | ((int32)b2 << 16) | ((int32)b1 << 8) | b0;

   if(start_time >= total_seconds || start_time < 0) {
      start_time = 0;
   }

   // ======================================
   // ATTENTE 8 HEURES
   // ======================================

   lcd_command(0x01);

   for(i = start_time; i < total_seconds; i++)
   {
      int32 remaining_seconds = total_seconds - i;
      
      update_display_and_dht(remaining_seconds);

      if(i % 60 == 0)
      {
         write_eeprom(EEPROM_TIME_ADDR,   (int8_t)(i >> 24));
         write_eeprom(EEPROM_TIME_ADDR+1, (int8_t)(i >> 16));
         write_eeprom(EEPROM_TIME_ADDR+2, (int8_t)(i >> 8));
         write_eeprom(EEPROM_TIME_ADDR+3, (int8_t)i);
      }

      delay_ms(1000); 
   }

   write_eeprom(EEPROM_TIME_ADDR, 0);
   write_eeprom(EEPROM_TIME_ADDR+1, 0);
   write_eeprom(EEPROM_TIME_ADDR+2, 0);
   write_eeprom(EEPROM_TIME_ADDR+3, 0);
}

// ======================================================
// DHT22 + LCD + CONTROLE STABLE (HYSTERESIS)
// ======================================================

void update_display_and_dht(int32 seconds_left)
{
   float rawTemp;
   float rawHum;
   
   char l_stat, f_stat, w_stat;

   if(dht22_lire(rawTemp, rawHum))
   {
      tempC = rawTemp;
      humidity = rawHum;
      
      // Vonjena ny alarme raha milamina ny raharaha
      output_low(BUZZER); 
      output_low(LED_ALERTE);

      // ======================================
      // CALIBRE LAMPE (HYSTERESIS STABLE)
      // ======================================
      // Raha mangatsiaka loatra (latsaky ny 37.5°C): velomina ny jiro
      if(tempC <= (TEMP_CONSIGNE - TEMP_HYSTERESIS))
      {
         output_high(LAMPE);
      }
      // Raha efa mafana tsara (mihoatra ny 37.7°C): vonoina ny jiro
      else if(tempC >= TEMP_CONSIGNE)
      {
         output_low(LAMPE);
      }

      // ======================================
      // CALIBRE HUMIDITE & VENTILO
      // ======================================
      // 1. Rehefa maina loatra (latsaky ny 45%): velomina ny RANO, vonoina ny VENTILO
      if(humidity <= (HUM_CONSIGNE - HUM_HYSTERESIS))
      {
         output_high(RANO);
         output_low(VENTILO);
      }
      // 2. Rehefa tafakatra eo amin'ny consigne (48%): vonoina aloha ny rano fa efa ampy
      else if(humidity >= HUM_CONSIGNE && humidity < HUM_MAX_VENTILO)
      {
         output_low(RANO);
         output_low(VENTILO); // mbola mangina ny ventilo
      }
      // 3. Raha sendra lena loatra ka mihoatra ny 52%: velomina ny ventilo mba hitsoka ny hamandoana hiala
      else if(humidity >= HUM_MAX_VENTILO)
      {
         output_low(RANO);
         output_high(VENTILO);
      }

      // ======================================
      // FIAROVANA / SECURITY ALARME
      // ======================================
      if(tempC >= ALERTE_TEMP_HAUTE || tempC <= ALERTE_TEMP_BASSE)
      {
         output_high(BUZZER); 
         output_high(LED_ALERTE); // Hirehitg mivantana koa ny LED alarme
      }

      // ======================================
      // LCD LIGNE 1
      // ======================================

      lcd_setcursor(0,0);

      char line1[17];
      sprintf(line1,"T:%0.1f H:%0.1f  ",tempC,humidity);
      lcd_print(line1);

      // ======================================
      // LCD LIGNE 2
      // ======================================

      int32 hours = seconds_left / 3600;
      int32 minutes = (seconds_left % 3600) / 60;

      lcd_setcursor(1,0);

      char line2[17];
      
      l_stat = input(LAMPE)   ? 'O' : 'X';
      f_stat = input(VENTILO) ? 'O' : 'X';
      w_stat = input(RANO)    ? 'O' : 'X';

      sprintf(line2,"%02ldh%02ldm L:%c F:%c W:%c", hours, minutes, l_stat, f_stat, w_stat);
      lcd_print(line2);
   }
   else
   {
      // REHEFA MANAO ERROR NY SENSOR
      output_high(BUZZER); 
      output_high(LED_ALERTE); // Mitselatra na mirehitra tsy mijanona
      output_low(LAMPE);
      output_low(VENTILO);
      output_low(RANO);

      lcd_setcursor(0,0);
      char* y="DHT22 ERROR    "; 
      lcd_print(y);

      lcd_setcursor(1,0);
      char* u="CHECK SENSOR   ";
      lcd_print(u);
   }
}

// ======================================================
// SERVO LOW LEVEL
// ======================================================

void servo_write_us(int16 pulse_us)
{
   if(pulse_us < SERVO_MIN_US)
   {
      pulse_us = SERVO_MIN_US;
   }

   if(pulse_us > SERVO_MAX_US)
   {
      pulse_us = SERVO_MAX_US;
   }

   output_high(SERVO_PIN);

   delay_us(pulse_us);

   output_low(SERVO_PIN);

   delay_us(SERVO_PERIOD - pulse_us);
}

// ======================================================
// ANGLE -> PWM
// ======================================================

void servo_write(int32 degrees) 
{
   int16 pulse_us;

   if(degrees > 180)
   {
      degrees = 180;
   }

   if(degrees < 0) 
   {
      degrees = 0;
   }

   pulse_us =
   SERVO_MIN_US +
   (int16)((int32)(SERVO_MAX_US - SERVO_MIN_US)
   * degrees / 180);

   servo_write_us(pulse_us);
}

// ======================================================
// HOLD POSITION
// ======================================================

void servo_hold(int32 degrees, int16 ms) 
{
   int16 i;

   int16 cycles = ms / 20;

   if(cycles < 1)
   {
      cycles = 1;
   }

   for(i = 0; i < cycles; i++)
   {
      servo_write(degrees);
   }
}
