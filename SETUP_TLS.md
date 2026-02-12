# IoT Projet - Setup Complet TLS/MQTT

## Vue d'ensemble

Ce projet utilise :
- **Arduino Uno R4 WiFi** : Récepteur avec servo + capteur luminosité
- **ZigBee** : Communication sécurisée (HMAC-SHA256) entre Émetteur et Récepteur
- **MQTT TLS** : Communication chiffrée avec authentification vers broker Mosquitto
- **Telegraf + InfluxDB + Grafana** : Stack monitoring/dashboards

## Setup rapide (5 min)

### 1. Générer les certificats TLS et le fichier passwords

```bash
cd mosquitto
.\setup_tls.ps1
```

Puis créez l'utilisateur Mosquitto :

```bash
docker run --rm -v "%cd%":/mosquitto eclipse-mosquitto mosquitto_passwd -c /mosquitto/passwd arduino_user
```

Entrez le password : `secure_password`

### 2. Démarrer les services Docker

```bash
docker compose up -d
```

Vérifiez que tout démarre :

```bash
docker compose logs
```

### 3. Charger le code Arduino

Ouvrez `script_arduino/Recepteur/Recepteur.ino` dans l'Arduino IDE :
- Assurez-vous que les pins et la config WiFi/MQTT correspondent
- Vérifiez les credentials MQTT : `arduino_user` / `secure_password`
- Téléversez sur l'Arduino Uno R4 WiFi

### 4. Tester

- Accédez à Grafana : http://localhost:3000 (admin/admin)
- Les données de luminosité et actions doivent apparaître dans InfluxDB
- Testez le bouton de mode repos : la LED intégrée s'allume et le message MQTT est publié

## Architecture de sécurité

| Communication | Protocole | Sécurité |
|:-|:-|:-|
| **Émetteur → Récepteur (ZigBee)** | SoftwareSerial | HMAC-SHA256 |
| **Récepteur → Broker MQTT** | WiFi | TLS 1.2 + Username/Password |
| **Broker → Telegraf** | Docker Network | TLS 1.2 + Username/Password |
| **Telegraf → InfluxDB** | Docker Network | HTTP (local) |

## Changements par rapport à la V1

✅ Mode repos maintenant publié sur MQTT  
✅ Debounce du bouton corrigé (bug classique)  
✅ Reconnexion MQTT non-bloquante  
✅ Servo non-bloquant  
✅ MQTT sécurisé avec TLS + authentification  
✅ Topic `mode_repos` ajouté au monitoring Telegraf  

## Dépannage

### Arduino ne détecte pas d'appuis sur le bouton

Vérifiez :
- Pin 4 : Bouton vers VCC, pull-down externe vers GND
- Serial Monitor : Affiche `Mode repos ACTIF/DESACTIVE` quand appuyé
- Logique de debounce : 50ms à attendre après changement

### Mosquitto ne démarre pas

```bash
docker logs mosquitto
```

Vérifiez :
- Fichiers `mosquitto/certs/server.{crt,key}` existent
- Fichier `mosquitto/passwd` existe
- Permissions des fichiers

### Credentials MQTT incorrects

Régénérez avec :

```bash
docker run --rm -v "mosquitto":/mosquitto eclipse-mosquitto mosquitto_passwd -D arduino_user /mosquitto/passwd
docker run --rm -v "mosquitto":/mosquitto eclipse-mosquitto mosquitto_passwd -a -b /mosquitto/passwd arduino_user secure_password
```

## Production vs Développement

**Développement (actuellement)** :
- Certificats auto-signés (setInsecure() activé)
- Username/password simples

**Production** :
- Générer certificats signés (CA)
- Remplacer `setInsecure()` par chargement du certificat
- Utiliser credentials forts
- Activer la vérification du certificat côté Arduino

## Fichiers modifiés

- `Recepteur.ino` : TLS + authentification + debounce corrigé
- `telegraf.conf` : TLS + authentification + topic mode_repos
- `docker-compose.yml` : Port 8883 + volumes certs/passwd
- `mosquitto/mosquitto.conf` : Listener TLS configuré

## Questions ?

Consultez les README détaillés :
- `mosquitto/README_TLS.md` : Configuration Mosquitto TLS
- Commentaires dans le code Arduino
