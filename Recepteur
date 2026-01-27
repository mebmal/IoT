#include <Servo.h>
#include <SoftwareSerial.h>

// === ZigBee ===
SoftwareSerial xbeeSerial(2, 3); // RX, TX

// === Servo ===
Servo servo;

const int capteurInterieur = A0;
const int seuilInterieur = 400;

int positionInitiale = 90;
int angleAllumer = positionInitiale + 90;
int angleEteindre = positionInitiale - 90;

int dernierOrdre = -1; // -1 = aucun ordre reçu
unsigned long dernierCheck = 0;
const unsigned long intervalCheck = 10000; // 10 secondes

bool lireEtatInterieur() {
  int somme = 0;
  for (int i = 0; i < 10; i++) {
    somme += analogRead(capteurInterieur);
    delay(5);
  }
  int moyenne = somme / 10;
  return moyenne < seuilInterieur;
}

void appuyerBouton(bool allumer) {
  Serial.print("Action servo : ");
  Serial.println(allumer ? "ALLUMER" : "ETEINDRE");

  servo.write(allumer ? angleAllumer : angleEteindre);
  delay(500);
  servo.write(positionInitiale);
}

void setup() {
  Serial.begin(115200);      // USB debug
  xbeeSerial.begin(9600);    // Communication ZigBee

  Serial.println("=== Arduino INTERIEUR (ZigBee) ===");

  servo.attach(9);
  servo.write(positionInitiale);
  delay(500);
}

void loop() {

  // Réception d'un ordre via ZigBee
  if (xbeeSerial.available()) {
    dernierOrdre = xbeeSerial.read();
    Serial.println(dernierOrdre);
    Serial.print("Ordre recu via ZigBee : ");
    Serial.println(dernierOrdre == 49 ? "ALLUMER" : "ETEINDRE");
  }

  if (dernierOrdre == -1) return;

  // Vérification toutes les 10 secondes
  if (millis() - dernierCheck >= intervalCheck) {
    dernierCheck = millis();

    bool lumiereAllumee = lireEtatInterieur();

    Serial.print("Luminosite interieure -> ");
    Serial.println(lumiereAllumee ? "ALLUMEE" : "ETEINTE");

    if (dernierOrdre == 49 && !lumiereAllumee) {
      Serial.println("Mismatch -> Tentative d'ALLUMAGE");
      appuyerBouton(true);
    }

    if (dernierOrdre == 48 && lumiereAllumee) {
      Serial.println("Mismatch -> Tentative d'EXTINCTION");
      appuyerBouton(false);
    }

    Serial.println("Verification terminee.\n");
  }
}
