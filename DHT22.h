#ifndef DHT22_H
#define DHT22_H

#define DHT22_PIN  PIN_D0

unsigned int8  dht22_rh1, dht22_rh2, dht22_t1, dht22_t2, dht22_csum;
unsigned int16 dht22_temp, dht22_humidity;
short          dht22_timeout;

void DHT22_Start() {
   output_low(DHT22_PIN);
   delay_ms(25);
   output_high(DHT22_PIN);
   delay_us(30);
   output_float(DHT22_PIN);
}

short DHT22_CheckResponse() {
   delay_us(40);
   if (!input(DHT22_PIN)) {
      delay_us(80);
      if (input(DHT22_PIN)) {
         delay_us(50);
         return 1;
      }
   }
   return 0;
}

unsigned int8 DHT22_ReadByte() {
   unsigned int8 i, k, data = 0;
   if (dht22_timeout) return 0;
   for (i = 0; i < 8; i++) {
      k = 0;
      while (!input(DHT22_PIN)) {
         k++;
         if (k > 100) { dht22_timeout = 1; return 0; }
         delay_us(1);
      }
      delay_us(30);
      if (!input(DHT22_PIN))
         bit_clear(data, (7 - i));
      else {
         bit_set(data, (7 - i));
         k = 0;
         while (input(DHT22_PIN)) {
            k++;
            if (k > 100) { dht22_timeout = 1; return 0; }
            delay_us(1);
         }
      }
   }
   return data;
}

short DHT22_Read() {
   dht22_timeout = 0;
   DHT22_Start();
   if (!DHT22_CheckResponse()) return 0;
   dht22_rh1  = DHT22_ReadByte();
   dht22_rh2  = DHT22_ReadByte();
   dht22_t1   = DHT22_ReadByte();
   dht22_t2   = DHT22_ReadByte();
   dht22_csum = DHT22_ReadByte();
   if (dht22_timeout) return 0;
   if (dht22_csum != ((dht22_rh1 + dht22_rh2 + dht22_t1 + dht22_t2) & 0xFF))
      return 0;
   dht22_humidity = (unsigned int16)dht22_rh1 << 8 | dht22_rh2;
   dht22_temp     = (unsigned int16)dht22_t1  << 8 | dht22_t2;
   return 1;
}

short dht22_lire(float &temp, float &hum) {
   if (!DHT22_Read()) return 0;

   hum = (float)dht22_humidity / 10.0;

   if (dht22_temp & 0x8000) {
      dht22_temp &= 0x7FFF;
      temp = -((float)dht22_temp / 10.0);
   } else {
      temp = (float)dht22_temp / 10.0;
   }
   return 1;
}

#endif
