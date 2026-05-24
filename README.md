# 🐣 Couveuse Automatique

Système automatique hifehezana ny **température** sy **humidité** amin’ny incubateur atody mba hanatsarana ny taux d’éclosion.

---

## 📌 Aperçu du projet
Ity projet ity dia mampiasa microcontrôleur hifehezana automatique ny tontolo iainan’ny atody ao anaty couveuse:

- Fanaraha-maso température (°C)
- Fanaraha-maso humidité (%)
- Contrôle chauffage (lampe / résistance)
- Affichage LCD
- (Optionnel) rotation des œufs

---

## ⚙️ Fonctionnalités
- 📊 Lecture capteur DHT22 (Temp + Humidité)
- 🔥 Contrôle automatique chauffage (ON/OFF via relais)
- 💧 Maintien humidité stable
- 🖥️ Affichage LCD 16x2
- ⚠️ Alarme raha mihoatra/ambany seuil

---

## 🧠 Logique du système
- Raha **température < seuil** → chauffage ON  
- Raha **température > seuil** → chauffage OFF  
- Raha **humidité < seuil** → humidificateur ON  
- Raha **humidité > seuil** → OFF  

---

## 🧰 Matériel utilisé
- PIC16F877A microcontroller na Arduino
- DHT22 temperature humidity sensor
- LCD 16x2 (I2C na parallèle)
- Module relais 5V
- Lampe / résistance chauffante
- Alimentation 5V / 12V

---

## 🔌 Schéma de connexion (exemple)

### DHT22 → Microcontrôleur
- VCC → 5V  
- GND → GND  
- DATA → PIN digital (ex: RB0)

### LCD 16x2
- RS, EN, D4-D7 → pins digital
- VCC → 5V
- GND → GND

### Relais
- IN → pin output (ex: RB1)
- VCC → 5V
- GND → GND

---

## 💻 Code principal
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
#define LED_ALERTE     PIN_B5  

// ======================================================
// SERVO
// ======================================================

#define SERVO_MIN_US   1000
#define SERVO_MAX_US   2000
#define SERVO_PERIOD   20000

// ======================================================
// COUVEUSE CONFIGURATION (CALIBRE FENO)
// ======================================================

#define TEMP_CONSIGNE   37.7
#define TEMP_HYSTERESIS  0.2  

#define HUM_CONSIGNE    48.0
#define HUM_HYSTERESIS   3.0  
#define HUM_MAX_VENTILO 52.0  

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

   // Fampisehoana voalohany (fenoina espace ho 16 karakterina raikitra)
   lcd_setcursor(0,0);
   char* d="COUVEUSE AUTO   ";
   lcd_print(d); 
   lcd_setcursor(1,0);
   char* s="SYSTEM READY    ";
   lcd_print(s); 

   delay_ms(3000);

   lcd_command(0x01); // Eto ihany no mamafa ecran indray mandeha ho an'ny raharaha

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
   // ROTATION OEUFS (Nalana ny lcd_command)
   // ======================================
   if(servo_side == 0)
   {
      lcd_setcursor(0,0);
      char* t="TURN LEFT       ";
      lcd_print(t); 
      lcd_setcursor(1,0);
      char* m="MOVING SERVO... ";
      lcd_print(m);

      servo_hold(0, 4000);
      servo_side = 1;
   }
   else
   {
      lcd_setcursor(0,0);
      char* f="TURN RIGHT      ";
      lcd_print(f);
      lcd_setcursor(1,0);
      char* g="MOVING SERVO... ";
      lcd_print(g);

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
   // ATTENTE 8 HEURES (Nalana ny lcd_command)
   // ======================================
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
// DHT22 + LCD + CONTROLE STABLE (NO BLINKING)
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
      
      output_low(BUZZER); 
      output_low(LED_ALERTE);

      // ======================================
      // CALIBRE LAMPE
      // ======================================
      if(tempC <= (TEMP_CONSIGNE - TEMP_HYSTERESIS))
      {
         output_high(LAMPE);
      }
      else if(tempC >= TEMP_CONSIGNE)
      {
         output_low(LAMPE);
      }

      // ======================================
      // CALIBRE HUMIDITE & VENTILO
      // ======================================
      if(humidity <= (HUM_CONSIGNE - HUM_HYSTERESIS))
      {
         output_high(RANO);
         output_low(VENTILO);
      }
      else if(humidity >= HUM_CONSIGNE && humidity < HUM_MAX_VENTILO)
      {
         output_low(RANO);
         output_low(VENTILO);
      }
      else if(humidity >= HUM_MAX_VENTILO)
      {
         output_low(RANO);
         output_high(VENTILO);
      }

      // ======================================
      // SECURITY ALARME
      // ======================================
      if(tempC >= ALERTE_TEMP_HAUTE || tempC <= ALERTE_TEMP_BASSE)
      {
         output_high(BUZZER); 
         output_high(LED_ALERTE); 
      }

      // ======================================
      // LCD LIGNE 1 : Voatantana ho 16 raikitra foana
      // ======================================
      lcd_setcursor(0,0);
      char line1[17];
      // Nampiana espace any aoriana mba hanapahana ny litera taloha rehetra
      sprintf(line1,"T:%0.1fC H:%0.1f%%   ", tempC, humidity);
      lcd_print(line1);

      // ======================================
      // LCD LIGNE 2 : Voatantana ho 16 raikitra foana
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
      output_high(BUZZER); 
      output_high(LED_ALERTE); 
      output_low(LAMPE);
      output_low(VENTILO);
      output_low(RANO);

      lcd_setcursor(0,0);
      char* v="DHT22 ERROR     ";
      lcd_print(v); 
      lcd_setcursor(1,0);
      char* y="CHECK SENSOR    ";
      lcd_print(y);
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
