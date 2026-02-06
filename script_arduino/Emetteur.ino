#include <SoftwareSerial.h>

SoftwareSerial xbeeSerial(2, 3); // RX, TX Zigbee
const int capteurLum = A0;

void setup() {
  Serial.begin(115200);       // Debug USB
  xbeeSerial.begin(9600);     // XBee
  Serial.println("Arduino TX XBee ready");
}

void loop() {
  int luminosite = analogRead(capteurLum);

  // Envoi de la valeur brute au XBee
  xbeeSerial.println(luminosite);

  // Debug
  Serial.print("Luminosité envoyée : ");
  Serial.println(luminosite);

  delay(10000);
}
