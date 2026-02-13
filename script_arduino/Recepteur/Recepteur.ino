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
const char* ssid = "𝙈𝙖𝙡𝙞𝙠'𝙨";
const char* password = "ycmalik69";

// === MQTT ===
const char* mqtt_server = "172.17.198.242"; // IP PC Flask
WiFiClient wifiClient;
PubSubClient client(wifiClient);

// === Variables ===
unsigned long dernierCheck = 0;
const unsigned long intervalCheck = 10000;

// === Reconnexion MQTT non bloquante ===
unsigned long lastReconnectAttempt = 0;
const unsigned long reconnectInterval = 2000;

// === Reconnexion WiFi non bloquante ===
unsigned long lastWiFiReconnectAttempt = 0;
const unsigned long wifiReconnectInterval = 5000;

// === Servo non bloquant ===
bool servoMoving = false;
unsigned long servoMoveStart = 0;
const unsigned long servoMoveDuration = 500;
int servoTargetAngle = 90;

// === Plage horaire ===
const int heureDebut = 7;
const int minuteDebut = 30;
const int heureFin = 20;
const int minuteFin = 0;
const int utcOffset = 1; // Décalage UTC en heures (1 = CET, 2 = CEST)

// === Synchronisation temps ===
unsigned long epochTime = 0;           // Temps Unix en secondes
unsigned long lastSyncMillis = 0;      // millis() au moment de la dernière sync
const unsigned long syncInterval = 3600000; // Re-sync toutes les heures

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

// ================= WIFI RECONNECT =================
// Try to reconnect once (non-blocking). Called periodically from loop().
void tryReconnectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;
  unsigned long now = millis();
  if (now - lastWiFiReconnectAttempt < wifiReconnectInterval) return;
  lastWiFiReconnectAttempt = now;

  Serial.print("Reconnexion WiFi...");
  WiFi.begin(ssid, password);
  // Attendre jusqu'à 5 secondes la connexion
  unsigned long startTime = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - startTime) < 5000) {
    delay(500);
    Serial.print(".");
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println(" OK");
    syncTime(); // Re-synchroniser l'heure avec le WiFi
  } else {
    Serial.println(" Ressai dans 5s...");
  }
}

// ================= MQTT RECONNECT =================
// Try to reconnect once (non-blocking). Called periodically from loop().
void tryReconnect() {
  if (client.connected()) return;
  unsigned long now = millis();
  if (now - lastReconnectAttempt < reconnectInterval) return;
  lastReconnectAttempt = now;

  Serial.print("Connexion MQTT...");
  if (client.connect("ArduinoSalleClient")) {
    Serial.println("OK");
    client.subscribe("iot/salle/lum");
  } else {
    Serial.print("Erreur MQTT : ");
    Serial.println(client.state());
  }
}

// ================= LECTEUR LUM INTERIEURE =================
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

// ================= VÉRIFICATION PLAGE HORAIRE =================
bool estDansPlageHoraire() {
  if (epochTime == 0) return true; // En attente de sync, permet les actions
  
  // Calculer le temps actuel basé sur epochTime + offset depuis lastSyncMillis
  unsigned long currentEpoch = epochTime + ((millis() - lastSyncMillis) / 1000);
  
  // Convertir en heure/jour locale (UTC + offset)
  uint32_t secondesParJour = currentEpoch % 86400;
  uint32_t jourDepuisEpoch = currentEpoch / 86400;
  
  int heureUTC = (secondesParJour / 3600) % 24;
  int minute = (secondesParJour / 60) % 60;
  
  // Appliquer le décalage horaire
  int heure = (heureUTC + utcOffset) % 24;
  if (heureUTC + utcOffset >= 24) {
    jourDepuisEpoch++;
  }
  
  // Calculer le jour de la semaine (0=jeudi 1/1/1970, 1=vendredi, etc.)
  // 4 = jeudi 1/1/1970. Lundi = 1, ..., vendredi = 5, samedi = 6, dimanche = 0
  int jourSemaine = (jourDepuisEpoch + 4) % 7;
  
  // DEBUG: afficher l'heure calculée
  Serial.print("[CHECK HEURE] UTC: ");
  Serial.print(heureUTC); Serial.print("h ");
  Serial.print(minute); Serial.print("m | Locale: ");
  Serial.print(heure); Serial.print("h ");
  Serial.print(minute); Serial.print("m | Jour: ");
  Serial.print(jourSemaine); Serial.print(" ");
  
  // Lundi (1) à Vendredi (5)
  if (jourSemaine < 1 || jourSemaine > 5) {
    Serial.println("(WEEK-END)");
    return false; // Week-end
  }
  
  int timeEnMinutes = heure * 60 + minute;
  int startEnMinutes = heureDebut * 60 + minuteDebut;
  int endEnMinutes = heureFin * 60 + minuteFin;
  
  bool dansPlage = (timeEnMinutes >= startEnMinutes && timeEnMinutes < endEnMinutes);
  Serial.print("(");
  Serial.print(startEnMinutes / 60); Serial.print("h");
  Serial.print(startEnMinutes % 60); Serial.print(" - ");
  Serial.print(endEnMinutes / 60); Serial.print("h");
  Serial.print(endEnMinutes % 60); 
  Serial.println(dansPlage ? ") ✓" : ") ✗");
  
  return dansPlage;
}

// ================= SYNCHRONISATION TEMPS =================
void syncTime() {
  unsigned long wifiTime = WiFi.getTime();
  if (wifiTime > 1000000000) { // Vérifier que l'heure est valide
    epochTime = wifiTime;
    lastSyncMillis = millis();
    Serial.print("Heure synchronisée : ");
    Serial.println(wifiTime);
  }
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

  // === Synchronisation temps via WiFi ===
  Serial.print("Synchronisation NTP...");
  int attempts = 0;
  while (epochTime == 0 && attempts < 20) {
    syncTime();
    if (epochTime == 0) {
      delay(500);
      Serial.print(".");
      attempts++;
    }
  }
  if (epochTime > 0) {
    Serial.println(" OK");
  } else {
    Serial.println(" (Impossible - continuant sans heure valide)");
  }

  // === Config pin bouton + LED ===
  // Bouton actif HIGH : utiliser une résistance pull-down externe, bouton connecté à VCC quand appuyé
  pinMode(buttonPin, INPUT);
  pinMode(sleepLedPin, OUTPUT);
  digitalWrite(sleepLedPin, LOW);

  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
}

// ================= LOOP =================
void loop() {
  // Reconnexion WiFi non bloquante
  tryReconnectWiFi();

  // Reconnexion MQTT non bloquante
  tryReconnect();
  client.loop();

  // === Re-synchronisation temps périodique ===
  static unsigned long lastSync = 0;
  if (millis() - lastSync >= syncInterval) {
    lastSync = millis();
    syncTime();
  }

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

    if (!estDansPlageHoraire()) {
      Serial.println("En dehors de la plage horaire (lun-ven 7h30-20h): actions suspendues");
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
