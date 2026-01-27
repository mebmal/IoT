#include <SoftwareSerial.h>
 
SoftwareSerial xbeeSerial(2, 3); // RX, TX Zigbee
const int capteurLum = A0;
const int seuilLuminosite = 100;
bool etatExterieur = false;
void setup() {
  Serial.begin(115200);       // Debug sur USB
  xbeeSerial.begin(9600);     // XBee sur D2/D3
  Serial.println("Arduino TX XBee ready");
}
 
void loop() {
  int luminosite = analogRead(capteurLum);
  Serial.println(luminosite);
  etatExterieur = (luminosite > seuilLuminosite);
  xbeeSerial.print(etatExterieur ? 1 : 0); // 1 : Allumer; 0 : Eteindre
  Serial.println(etatExterieur ? 1 : 0);
  Serial.println(etatExterieur ? "Pas assez lumineux -> Allumer " : "Assez lumineux -> Eteindre");
 
  delay(2000);
}
