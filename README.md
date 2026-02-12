# 🏢 Système Automatisé de Gestion d'Éclairage IoT - Réduction de Consommation Énergétique

**Auteur :** FISA A4 INFO  
**Date :** 2026  
**Objectif :** Réduire la consommation énergétique des salles grâce à une automatisation intelligente de l'éclairage

---

## 📋 Table des matières

1. [Vision](#-vision)
2. [Objectifs](#-objectifs)
3. [Architecture](#-architecture)
4. [Technologies](#-technologies)
5. [Installation](#-installation)
6. [Utilisation](#-utilisation)
7. [Sécurité](#-sécurité)
8. [Monitoring](#-monitoring)
9. [Dépannage](#-dépannage)

---

## 🎯 Vision

Ce projet déploie un **système autonome et sécurisé** de gestion d'éclairage capable d'optimiser la consommation énergétique des bâtiments en :
- **Détectant** la luminosité extérieure via un capteur ZigBee basse consommation
- **Mesurant** la luminosité intérieure en temps réel
- **Décidant automatiquement** d'allumer ou d'éteindre l'éclairage selon les conditions
- **Permettant le contrôle à distance** via MQTT sécurisé
- **Offrant une sauvegarde manuelle** avec un bouton de mode repos

---

## 💡 Objectifs

### Primaire : Réduire la consommation énergétique
| Scénario | Action | Économie |
|:---------|:-------|:---------|
| **Jour ensoleillé** | Lumière 💡 OFF | 5-8 kWh/jour par salle |
| **Complémentaire sombre** | Lumière 💡 ON | Éclairage nécessaire |
| **Mode repos** | Toutes actions suspendues | 100% économie en mode repos |

### Secondaire : Confort et flexibilité
- ✅ Commandes MQTT à distance (smartphone, PC)
- ✅ Mode automatique (détection IA-like) + mode manuel
- ✅ Feedback en temps réel sur les dashboards Grafana
- ✅ Historique des consommations pour optimisation

### Tertaire : Sécurité et fiabilité
- 🔐 Communications chiffrées (TLS + HMAC-SHA256)
- 🔐 Authentification des émetteurs
- 🔐 Détection des messages altérés
- 📊 Monitoring centralisé + alertes

---

## 🏗️ Architecture

```
┌─────────────────────────────────────────────────────────┐
│              SYSTÈME DE GESTION D'ÉCLAIRAGE             │
└─────────────────────────────────────────────────────────┘
                             │
        ┌────────────────────┼────────────────────┐
        │                    │                    │
   ┌────▼────┐          ┌────▼────┐         ┌────▼──────┐
   │ ÉMETTEUR│          |RÉCEPTEUR│         │ BROKER    │
   │ ZigBee  │          │  WiFi   │         │ MQTT TLS  │
   │ (Capteur│◄──HMAC──►│(Arduino)|◄──TLS──►|(Mosquitto)|
   │  Ext.)  │          │  R4     │         │           │
   └─────────┘          │ (Servo) │         └────┬──────┘
                        │ (LED)   │              │
                        │ (Bouton)│              │
                        └────┬────┘              │
                             │                   │
                    ┌────────┴───────────────────┤
                    │                            │
              ┌─────▼─────┐                ┌─────▼──────┐
              │  Telegraf  │               │ InfluxDB   │
              │   TLS      │────HTTP────►  │   V2       │
              └────────────┘               └─────┬──────┘
                                                 │
                                           ┌─────▼──────┐
                                           │  Grafana   │
                                           │ Dashboards │
                                           └────────────┘
```

### Flux de données

1. **Émetteur → Récepteur** : ZigBee sécurisé (HMAC-SHA256)
   - Mesure luminosité extérieure toutes les 10s
   - Signe avec HMAC pour éviter les spoofs

2. **Récepteur → Broker MQTT** : WiFi chiffré (TLS 1.2)
   - Publie luminosité intérieure/extérieure
   - Reçoit commandes intelligentes/manuelles
   - Gère mode repos (LED + publication)

3. **Broker → Stack Monitoring** : Collecte par Telegraf (TLS)
   - Récupère métriques MQTT
   - Envoie à InfluxDB pour stockage
   - Affiche dans Grafana

---

## 🛠️ Technologies

### Hardware
| Composant | Spécificité | Consommation |
|:----------|:-----------|:------------|
| **Arduino Uno R4 WiFi** | Microcontrôleur 48 MHz | ~80 mA actif |
| **Module XBee ZigBee** | Communication basse consommation | ~50 mA TX |
| **Servo moteur 180°** | Actionneur léger | ~700 mA peak |
| **Capteur luminosité** | Analog 10-bit | <1 mA |
| **LED intégrée** | Feedback mode repos | ~20 mA |

### Logiciels
| Couche | Technologie | Rôle |
|:------|:-----------|:------|
| **Communication sécurisée** | TLS 1.2 + HMAC-SHA256 | Chiffrement + authentification |
| **Broker MQTT** | Eclipse Mosquitto | Central de contrôle |
| **Monitoring** | Telegraf + InfluxDB | Collecte + stockage métriques |
| **Visualisation** | Grafana | Dashboards temps réel |
| **Orchestration** | Docker Compose | Déploiement simplifié |

### Protocoles
- **ZigBee** : 2.4 GHz, faible portée (100m), très basse consommation
- **WiFi (802.11n)** : Plus rapide que ZigBee, consommation modérée
- **MQTT** : Publish/Subscribe léger, idéal pour IoT

---

## 📦 Installation

### Prérequis
- Docker + Docker Compose
- Arduino Uno R4 WiFi + câble USB
- Module XBee ZigBee
- Capteur luminosité analogique
- Servo moteur 180°
- Bouton poussoir + pull-down résistance
- OpenSSL (pour certificats TLS)

### 1️⃣ Génération des certificats TLS

```bash
cd mosquitto
.\setup_tls.ps1
```

Créez l'utilisateur MQTT :

```bash
docker run --rm -v "%cd%\mosquitto":/mosquitto \
  eclipse-mosquitto \
  mosquitto_passwd -c /mosquitto/passwd arduino_user
```

**Password : `secure_password`**

### 2️⃣ Démarrer les services Docker

```bash
docker compose up -d
```

Vérifiez l'état :

```bash
docker compose logs -f
```

Services actifs :
- ✅ **Mosquitto** : Port 1883 (TCP) + 8883 (TLS)
- ✅ **InfluxDB** : Port 8086
- ✅ **Telegraf** : Lecteur MQTT
- ✅ **Grafana** : Port 3000

### 3️⃣ Configuration Arduino

**Câblage physique :**

```
Arduino Uno R4 WiFi
├─ Pin 0 (RX) ────► ZigBee TX
├─ Pin 1 (TX) ────► ZigBee RX  
├─ Pin 4 ────► Bouton poussoir (vers VCC) + Pull-down vers GND
├─ Pin 9 ────► Servo PWM
├─ A0 ────► Capteur luminosité intérieure
├─ LED_BUILTIN (pin 13) ────► LED intégrée (Mode repos)
├─ 5V ────► Alimentation capteur
└─ GND ────► Masse commune
```

**Configuration WiFi/MQTT dans `Recepteur.ino` :**

```cpp
const char* ssid = "VOTRE_SSID";
const char* password = "VOTRE_PASSWORD";
const char* mqtt_server = "10.234.159.242";  // IP du PC/serveur
const int mqtt_port = 8883;  // TLS
const char* mqtt_user = "arduino_user";
const char* mqtt_password = "secure_password";
```

**Seuils de luminosité à ajuster :**

```cpp
const int seuilInterieur = 400;   // Seuil luminosité intérieure
const int seuilExterieur = 400;   // Seuil luminosité extérieure
```

### 4️⃣ Téléverser le code

1. Ouvrez `script_arduino/Recepteur/Recepteur.ino` dans Arduino IDE
2. Sélectionnez : **Board = Arduino Uno R4 WiFi**
3. Sélectionnez le port COM correct
4. Cliquez **Upload** (➜)

---

## 🎮 Utilisation

### Mode Automatique
L'Arduino décide automatiquement :
- **Lumière OFF** : Luminosité intérieure **ET** extérieure > seuil
- **Lumière ON** : Luminosité < seuil
- **Bloquée OFF** : Si l'extérieur est sombre (sécurité)

### Mode Manuel (MQTT)
Envoyez des commandes sur le topic `iot/salle/lum` :

```bash
# Allumer
mosquitto_pub -h 10.234.159.242 -p 8883 \
  -u arduino_user -P secure_password \
  -t "iot/salle/lum" -m "on" \
  --cafile mosquitto/certs/server.crt

# Éteindre
mosquitto_pub -h 10.234.159.242 -p 8883 \
  -u arduino_user -P secure_password \
  -t "iot/salle/lum" -m "off" \
  --cafile mosquitto/certs/server.crt
```

### Mode Repos (Bouton + LED)
- **Appuyez** sur le bouton (pin 4) → Mode repos **ON**
- LED intégrée **s'allume** → Confirmation
- Toutes actions suspendues
- Le système publie l'état sur `iot/salle/mode_repos`

### Monitoring (Grafana)

1. Accédez à http://localhost:3000
2. **Connexion** : admin / admin
3. Visualisez les métriques :
   - Luminosité intérieure (temps réel)
   - Luminosité extérieure (ZigBee)
   - État du servo (ON/OFF)
   - État du mode repos (ACTIF/DESACTIVE)

---

## 🔐 Sécurité

### Communication ZigBee → Arduino

**Mécanisme :** HMAC-SHA256

```
Format trame : VALUE|HMAC
Exemple :     450|a3f2d9e8c1b4a7f6e2d9c8b4a7f6e2d9c8b4a7f6e2d9c8b4a7f6e2d9c8b4a7
```

**Vérification :**
- Arduino reçoit la trame
- Recalcule HMAC avec sa clé secrète
- Rejette si HMAC ne correspond pas :
  ```
  HMAC invalide → message rejeté
  ```

**Clé secrète partagée :**
```cpp
const char* SECRET_KEY = "CLE_SECRETE_IOT_2026";
```
⚠️ À changer en production

### Communication Arduino → Mosquitto

**Protocole :** MQTT over TLS 1.2

```
- Port 8883 (vs 1883 sans TLS)
- Authentification : arduino_user / secure_password
- Certificats auto-signés (dev) → CA-signés (prod)
```

**Verification des certificats :**
```cpp
wifiClient.setInsecure();  // Dev : ignorer certificats
// En production : charger le certificat du CA
// wifiClient.setCACert(ca_cert_pem);
```

### Best Practices appliquées

✅ **Authentification** : HMAC + username/password  
✅ **Chiffrement** : TLS 1.2  
✅ **Intégrité** : Vérification HMAC + TLS  
✅ **Logs** : Serial + InfluxDB pour audit  

---

## 📊 Monitoring

### Topics MQTT publiés

| Topic | Type | Fréquence | Exemple |
|:------|:-----|:---------|:---------|
| `iot/salle/luminosite_interieure` | int | 10s | `350` |
| `iot/salle/luminosite_exterieure` | int | À la réception ZigBee | `600` |
| `iot/salle/action` | string | Sur changement | `ALLUMER` / `ETEINDRE` |
| `iot/salle/mode_repos` | string | Sur appui bouton | `ACTIF` / `DESACTIVE` |

### Dashboards Grafana

1. **Luminosité en temps réel**
   - Graphique intérieure vs extérieure
   - Seuils visualisés
   - Prédiction d'actions

2. **Historique consommation**
   - Durée allumage/jour
   - Économies estimées
   - Tendances saisonnières

3. **Santé du système**
   - État MQTT (connected/disconnected)
   - Erreurs ZigBee
   - Mode repos activations

### InfluxDB (Stockage)

Base de données : `iot_data`  
Organisation : `iot`  
Token : *(voir docker-compose.yml)*

Requête exemple :
```sql
SELECT * FROM luminosite_interieure 
WHERE time > now() - 1h
```

---

## 🐛 Dépannage

### Arduino ne reçoit pas les données ZigBee

**Symptôme :** Serial affiche "En attente de luminosité extérieure..."

**Cause probable :** Connexion ZigBee instable

**Solutions :**
1. Vérifiez les câbles RX/TX (pins 2-3)
2. Testez avec un programme simple ZigBee
3. Vérifiez que l'émetteur fonctionne (LED de l'autre Arduino)

### Bouton ne déclenche pas le mode repos

**Symptôme :** Aucune réaction en appuyant sur le bouton

**Cause probable :** Débounce ou câblage

**Solutions :**
1. Vérifiez le câblage (pin 4 → VCC via bouton, pull-down vers GND)
2. Augmentez `debounceDelay` à 100 ms si rebonds persistants
3. Testez en Serial Monitor (doit afficher `Mode repos...`)

### Mosquitto ne démarre pas (TLS)

**Symptôme :** `docker logs mosquitto` affiche des erreurs

**Causes :**
1. Certificats manquants → Exécutez `./setup_tls.ps1`
2. Permissions insuffisantes → `chmod 644 certs/* passwd`
3. Fichier passwd introuvable → Régénérez avec docker

```bash
docker run --rm -v mosquitto:/mosquitto eclipse-mosquitto \
  mosquitto_passwd -c /mosquitto/passwd arduino_user
```

### Telegraf ne se connecte pas à Mosquitto

**Log :** `error connecting to server [...] connection refused`

**Cause :** Authentification MQTT incorrecte ou certificat refusé

**Solutions :**
1. Vérifiez les credentials dans `telegraf/telegraf.conf`
2. Assurez-vous que `insecure_skip_verify = true` (dev) ou que le certificat est chargé (prod)
3. Testez manuellement avec `mosquitto_sub` :

```bash
mosquitto_sub -h localhost -p 8883 \
  -u arduino_user -P secure_password \
  -t "iot/salle/#" \
  --insecure
```

---

## 📈 Résultats attendus

### Consommation énergétique
- **Avant :** Lumières ON 24h/24 → ~200 kWh/mois/salle
- **Après :** Lumières ON ~30% du temps → ~60 kWh/mois/salle
- **Économie :** ~70% (-140 kWh/mois/salle)

### ROI (Return on Investment)
Estimé à **6-12 mois** avec un coût initial de ~€150-200/salle

### Empreinte carbone
Réduction : ~120 kg CO₂/an/salle (équivalent 500 km en voiture)

---

## 🔄 Maintenance

### Mise à jour Firmware Arduino
1. Modifiez le code dans Arduino IDE
2. Branchez l'Arduino
3. Cliquez **Upload**
4. Pas d'interruption des données MQTT pendant le téléversement

### Rotation des credentials MQTT
```bash
docker exec mosquitto mosquitto_passwd /mosquitto/config/passwd arduino_user
```

### Sauvegarde InfluxDB
```bash
docker exec influxdb influx backup /var/lib/influxdb2/backup
```

---

## 📞 Support

**Documentation complète :**
- `mosquitto/README_TLS.md` : Configuration Mosquitto
- `SETUP_TLS.md` : Guide complet du setup
- Code commenté dans `script_arduino/Recepteur/Recepteur.ino`

**Contacts :**
- FISA A4 INFO
- Année académique 2025-2026

---

## 📄 Licence

Projet pédagogique - CESI  
Utilisez librement pour éducation et recherche.

---

**Dernière mise à jour :** Février 2026  
**Version :** 2.0 (TLS + Debounce corrigé)
