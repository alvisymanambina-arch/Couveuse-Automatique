#ifndef DHT22_H
#define DHT22_H

#define DHTPIN PIN_D2

bool attendreEtat(uint8_t etat, unsigned int16 timeout) {
   while (input(DHTPIN) != etat) {
      if (--timeout == 0)
         return false;
      delay_us(1);
   }
   return true;
}

bool dht22_lire(float &temp, float &hum) {
   uint8_t bits[5] = { 0, 0, 0, 0, 0 };
   
   // Start signal
   output_drive(DHTPIN);
   output_low(DHTPIN);
   delay_ms(20);
   output_high(DHTPIN);
   delay_us(40);
   output_float(DHTPIN); // Atao INPUT
   
   if (!attendreEtat(LOW, 10000)) return false;
   if (!attendreEtat(HIGH, 10000)) return false;
   if (!attendreEtat(LOW, 10000)) return false;
   
   for (int i = 0; i < 40; i++) {
      if (!attendreEtat(HIGH, 10000)) return false;
      
      // Kajy fotoana tsotra fampiasana dika us
      int16 k = 0;
      while(input(DHTPIN) == HIGH) {
         k++;
         delay_us(1);
         if(k > 100) break;
      }
      
      bits[i / 8] <<= 1;
      if (k > 40) { bits[i / 8] |= 1; }
   }
   
   uint8_t checksum = (bits[0] + bits[1] + bits[2] + bits[3]) & 0xFF;
   if (bits[4] != checksum) return false;
   
   hum = ((bits[0] << 8) | bits[1]) * 0.1;
   temp = (((bits[2] & 0x7F) << 8) | bits[3]) * 0.1;
   if (bits[2] & 0x80) { temp = -temp; }
   return true;
}

#endif
