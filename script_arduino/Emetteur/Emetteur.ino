#include <SoftwareSerial.h>
#include "sha256.h"

// ===== Clé secrète partagée =====
const char* SECRET_KEY = "CLE_SECRETE_IOT_2026";

// ===== ZigBee =====
SoftwareSerial xbeeSerial(2, 3); // RX, TX
const int capteurLum = A0;

// ===== Fonction HMAC =====
String hmacHex(String msg) {
  uint8_t out[32];
  hmac_sha256(
    (uint8_t*)SECRET_KEY, strlen(SECRET_KEY),
    (uint8_t*)msg.c_str(), msg.length(),
    out
  );

  String s = "";
  for (int i = 0; i < 32; i++) {
    if (out[i] < 16) s += "0";
    s += String(out[i], HEX);
  }
  return s;
}

// ===== SETUP =====
void setup() {
  Serial.begin(115200);
  xbeeSerial.begin(9600);
  Serial.println("✅ Arduino TX ZigBee sécurisé prêt");
}

// ===== LOOP =====
void loop() {
  int luminosite = analogRead(capteurLum);

  // Conversion en String
  String msg = String(luminosite);

  // Calcul HMAC
  String hmac = hmacHex(msg);

  // Envoi ZigBee sécurisé
  xbeeSerial.println(msg + "|" + hmac);

  // Debug
  Serial.print("Envoyé : ");
  Serial.print(msg);
  Serial.print(" | HMAC : ");
  Serial.println(hmac);

  delay(10000);
}
