#ifndef LCDI2C_H
#define LCDI2C_H

#define SCL       PIN_D4
#define SDA       PIN_D5
#define BACKLIGHT 0x08
#include <string.h>

void start_i2c();
void stop_i2c();
void write_i2c(unsigned int8 data);
void lcd_pulse(unsigned int8 data);
void lcd_command(unsigned int8 cmd);
void lcd_send(unsigned int8 data, int1 mode);
void lcd_write(char c);
void lcd_print(char* str);
void lcd_setcursor(unsigned int8 row, unsigned int8 col);
void lcd_init();

void start_i2c() {
   output_high(SDA);
   output_high(SCL);
   delay_us(5);
   output_low(SDA);
   delay_us(5);
   output_low(SCL);
}

void stop_i2c() {
   output_low(SDA);
   output_high(SCL);
   delay_us(5);
   output_high(SDA);
   delay_ms(5);
}

void write_i2c(unsigned int8 data) {
   unsigned int8 i;
   for (i = 0; i < 8; i++) {
      if (data & 0x80)
         output_high(SDA);
      else
         output_low(SDA);
      output_high(SCL);
      delay_us(5);
      output_low(SCL);
      data <<= 1;
   }
   output_float(SDA);
   output_high(SCL);
   delay_us(5);
   output_low(SCL);
}

void lcd_pulse(unsigned int8 data) {
   start_i2c();
   write_i2c(0x27 << 1);
   write_i2c(data | 0x04 | BACKLIGHT);
   write_i2c((data & ~0x04) | BACKLIGHT);
   stop_i2c();
   delay_us(50);
}

void lcd_send(unsigned int8 data, int1 mode) {
   unsigned int8 h = (data & 0xF0)        | (mode ? 0x01 : 0x00);
   unsigned int8 l = ((data << 4) & 0xF0) | (mode ? 0x01 : 0x00);
   lcd_pulse(h);
   lcd_pulse(l);
}

void lcd_command(unsigned int8 cmd) {
   lcd_send(cmd, 0);
}

void lcd_write(char c) {
   lcd_send((unsigned int8)c, 1);
}

void lcd_print(char* str) {
   while (*str)
      lcd_write(*str++);
}

void lcd_setcursor(unsigned int8 row, unsigned int8 col) {
   unsigned int8 address;
   if (row == 0)      address = 0x00 + col;
   else               address = 0x40 + col;
   lcd_command(0x80 | address);
}

void lcd_init() {
   output_drive(SDA);
   output_drive(SCL);
   delay_ms(50);
   lcd_command(0x02);
   lcd_command(0x28);
   lcd_command(0x0C);
   lcd_command(0x06);
   lcd_command(0x01);
   delay_ms(200);
}

#endif
