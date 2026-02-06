#include <Servo.h>
#include <SoftwareSerial.h>
#include <WiFiS3.h>
#include <PubSubClient.h>

#include "sha256.h"

const char* SECRET_KEY = "CLE_SECRETE_IOT_2026";

String hmacHex(String msg) {
  uint8_t out[32];
  hmac_sha256(
    (uint8_t*)SECRET_KEY, strlen(SECRET_KEY),
    (uint8_t*)msg.c_str(), msg.length(),
    out
  );
  String s="";
  for(int i=0;i<32;i++){ if(out[i]<16)s+="0"; s+=String(out[i],HEX);}
  return s;
}


// === ZigBee ===
SoftwareSerial xbeeSerial(2, 3); // RX, TX

// === Servo ===
Servo servo;
int positionInitiale = 90;
int angleAllumer = positionInitiale + 90;
int angleEteindre = positionInitiale - 90;

// === Luminosité ===
const int capteurInterieur = A0;
const int seuilInterieur = 400;
const int seuilExterieur = 400;

// === WIFI ===
const char* ssid = "AndroidAP5F4A";
const char* password = "rycu3874";

// === MQTT ===
const char* mqtt_server = "192.168.43.71"; // IP PC Flask
WiFiClient wifiClient;
PubSubClient client(wifiClient);

// === Variables ===
unsigned long dernierCheck = 0;
const unsigned long intervalCheck = 10000;

bool ordreAllumer = false;        // Commande MQTT
int luminositeExterieure = -1;    // Reçue via ZigBee

// ================= MQTT CALLBACK =================
void callback(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }

  Serial.print("Topic MQTT : ");
  Serial.println(topic);
  Serial.print("Message : ");
  Serial.println(msg);

  if (String(topic) == "iot/salle/lum") {
    if (msg == "on") ordreAllumer = true;
    if (msg == "off") ordreAllumer = false;
  }
}

// ================= MQTT RECONNECT =================
void reconnect() {
  while (!client.connected()) {
    Serial.print("Connexion MQTT...");
    if (client.connect("ArduinoSalleClient")) {
      Serial.println("OK");
      client.subscribe("iot/salle/lum");
    } else {
      Serial.print("Erreur MQTT : ");
      Serial.println(client.state());
      delay(2000);
    }
  }
}

// ================= LECTURE LUM INTERIEURE =================
int lireLuminositeInterieure() {
  int somme = 0;
  for (int i = 0; i < 10; i++) {
    somme += analogRead(capteurInterieur);
    delay(5);
  }
  return somme / 10;
}

bool lumiereAllumee(int lum) {
  return lum < seuilInterieur;
}

// ================= SERVO =================
void appuyerBouton(bool allumer) {
  Serial.print("Servo : ");
  Serial.println(allumer ? "ALLUMER" : "ETEINDRE");

  servo.write(allumer ? angleAllumer : angleEteindre);
  delay(500);
  servo.write(positionInitiale);

  client.publish("iot/salle/action", allumer ? "ALLUMER" : "ETEINDRE");
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);
  xbeeSerial.begin(9600);

  servo.attach(9);
  servo.write(positionInitiale);

  Serial.print("Connexion WiFi...");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println(" OK");

  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
}

// ================= LOOP =================
void loop() {
  if (!client.connected()) reconnect();
  client.loop();

  // ===== Réception ZigBee sécurisée =====
  if (xbeeSerial.available()) {
    String trame = xbeeSerial.readStringUntil('\n');
    trame.trim();

    int sep = trame.indexOf('|');
    if (sep < 0) {
      Serial.println("Trame invalide (pas de |)");
      return;
    }

    String valeurStr = trame.substring(0, sep);
    String hmacRecu  = trame.substring(sep + 1);

    String hmacCalc = hmacHex(valeurStr);

    if (hmacRecu != hmacCalc) {
      Serial.println("HMAC invalide → message rejeté");
      return;
    }

    luminositeExterieure = valeurStr.toInt();
    Serial.print("Luminosité extérieure authentifiée : ");
    Serial.println(luminositeExterieure);

    client.publish(
      "iot/salle/luminosite_exterieure",
      String(luminositeExterieure).c_str()
    );
  }

  // ===== Vérification périodique =====
  if (millis() - dernierCheck >= intervalCheck) {
    dernierCheck = millis();

    // sécurité : pas encore de donnée extérieure
    if (luminositeExterieure < 0) {
      Serial.println("En attente de luminosité extérieure...");
      return;
    }

    int lumInt = lireLuminositeInterieure();
    bool etat = lumiereAllumee(lumInt);

    client.publish("iot/salle/luminosite_interieure", String(lumInt).c_str());

    // === Logique automatique ===
    if (lumInt > seuilInterieur &&
        luminositeExterieure > seuilExterieur &&
        !etat) {
      Serial.println("Allumage auto (int + ext sombres)");
      appuyerBouton(true);
    }

    // === Commande MQTT ===
    if (ordreAllumer && !etat) {
      appuyerBouton(true);
    }

    if (!ordreAllumer && etat) {
      if (luminositeExterieure >= seuilExterieur) {
        Serial.println("Extinction bloquée (extérieur sombre)");
      } else {
        appuyerBouton(false);
      }
    }

    Serial.println("----------------------");
  }
}
