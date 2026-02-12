#include <Servo.h>
#include <SoftwareSerial.h>
#include <WiFiS3.h>
#include <WiFiSSLClient.h>
#include <PubSubClient.h>
#include "cert.h"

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
const char* ssid = "𝙈𝙖𝙡𝙞𝙠'𝙨";
const char* password = "ycmalik69";

// === MQTT ===
const char* mqtt_server = "10.234.159.242"; // IP du broker Mosquitto
const int mqtt_port = 8883; // TLS/SSL
const char* mqtt_user = "arduino_user";
const char* mqtt_password = "secure_password";
WiFiSSLClient wifiClient;
PubSubClient client(wifiClient);

// === Variables ===
unsigned long dernierCheck = 0;
const unsigned long intervalCheck = 10000;

// === Reconnexion MQTT non bloquante ===
unsigned long lastReconnectAttempt = 0;
const unsigned long reconnectInterval = 2000;

// === Servo non bloquant ===
bool servoMoving = false;
unsigned long servoMoveStart = 0;
const unsigned long servoMoveDuration = 500;
int servoTargetAngle = 90;

bool ordreAllumer = false;        // Commande MQTT
int luminositeExterieure = -1;    // Reçue via ZigBee

// === Mode repos (sleep) ===
const int buttonPin = 4;          // bouton poussoir externe (GPIO) - wiring: button -> VCC when pressed
const int sleepLedPin = LED_BUILTIN; // LED intégrée
bool sleepMode = false;
unsigned long lastButtonChange = 0;
const unsigned long debounceDelay = 50;
int lastReading = LOW;        // dernière lecture brute
int buttonState = LOW;        // état stable (après debounce)

// ================= MQTT CALLBACK =================A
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
// Try to reconnect once (non-blocking). Called periodically from loop().
void tryReconnect() {
  if (client.connected()) return;
  unsigned long now = millis();
  if (now - lastReconnectAttempt < reconnectInterval) return;
  lastReconnectAttempt = now;

  Serial.print("Connexion MQTT TLS...");
  if (client.connect("ArduinoSalleClient", mqtt_user, mqtt_password)) {
    Serial.println("OK");
    client.subscribe("iot/salle/lum");
  } else {
    Serial.print("Erreur MQTT : ");
    Serial.println(client.state());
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

  if (sleepMode) {
    Serial.println("Mode repos actif -> action ignoree");
    return;
  }

  // Démarrer le mouvement du servo de manière non bloquante
  servoTargetAngle = allumer ? angleAllumer : angleEteindre;
  servo.write(servoTargetAngle);
  servoMoveStart = millis();
  servoMoving = true;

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

  wifiClient.setCACert(ca_cert);

  // NOTE: this board's TLS client does not implement `setInsecure()`

  // --- Test de connexion TLS directe pour debugging ---
  Serial.print("Test socket TLS vers "); Serial.print(mqtt_server); Serial.print(":"); Serial.println(mqtt_port);
  if (wifiClient.connect(mqtt_server, mqtt_port)) {
    Serial.println("Socket TLS: connecté");
    wifiClient.stop();
  } else {
    Serial.println("Socket TLS: échec de connexion");
  }


  // === Config pin bouton + LED ===
  // Bouton actif HIGH : utiliser une résistance pull-down externe, bouton connecté à VCC quand appuyé
  pinMode(buttonPin, INPUT);
  pinMode(sleepLedPin, OUTPUT);
  digitalWrite(sleepLedPin, LOW);

  // Désactiver la vérification du certificat (développement)
  // En production, charger le certificat réel

  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
}

// ================= LOOP =================
void loop() {
  // Reconnexion MQTT non bloquante
  tryReconnect();
  client.loop();

  // Gestion non bloquante du servo : revenir en position initiale après duration
  if (servoMoving) {
    if (millis() - servoMoveStart >= servoMoveDuration) {
      servo.write(positionInitiale);
      servoMoving = false;
    }
  }

  // ---- Lecture du bouton pour basculer le mode repos (debounce correct) ----
  int reading = digitalRead(buttonPin);
  if (reading != lastReading) {
    lastButtonChange = millis();
    lastReading = reading;
  }

  if ((millis() - lastButtonChange) > debounceDelay) {
    // si l'état stabilisé a changé
    if (reading != buttonState) {
      buttonState = reading;
      // front montant (appui) — bouton actif HIGH
      if (buttonState == HIGH) {
        sleepMode = !sleepMode;
        Serial.print("Mode repos ");
        Serial.println(sleepMode ? "ACTIF (bouton)" : "DESACTIVE (bouton)");
        // Envoi de l'état du mode repos via MQTT
        client.publish("iot/salle/mode_repos", sleepMode ? "ACTIF" : "DESACTIVE");
      }
    }
  }
  digitalWrite(sleepLedPin, sleepMode ? HIGH : LOW);

  // ===== Réception ZigBee sécurisée =====
  if (xbeeSerial.available()) {
    String trame = xbeeSerial.readStringUntil('\n');
    trame.trim();

    Serial.print("Trame brute recu: '");
    Serial.print(trame);
    Serial.println("'");

    int sep = trame.indexOf('|');
    if (sep < 0) {
      Serial.println("Trame invalide (pas de |)");
      Serial.print("Longueur trame: "); Serial.println(trame.length());
      return;
    }

    String valeurStr = trame.substring(0, sep);
    String hmacRecu  = trame.substring(sep + 1);

    String hmacCalc = hmacHex(valeurStr);

    if (hmacRecu != hmacCalc) {
      Serial.println("HMAC invalide → message rejeté");
      Serial.print("HMAC recu : "); Serial.println(hmacRecu);
      Serial.print("HMAC calc : "); Serial.println(hmacCalc);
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

    if (sleepMode) {
      Serial.println("Mode repos actif: mesures et actions suspendues");
      Serial.println("----------------------");
      return;
    }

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
