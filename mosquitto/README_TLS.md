# Configuration Mosquitto TLS

## Prérequis

- OpenSSL (disponible sur Windows, Linux, macOS)
- Docker + Docker Compose

## Étapes de configuration

### 1. Générer les certificats TLS

Exécutez le script PowerShell depuis ce dossier :

```powershell
.\setup_tls.ps1
```

Cela génère :
- `certs/server.crt` : Certificat auto-signé
- `certs/server.key` : Clé privée

### 2. Créer le fichier de passwords

Exécutez cette commande Docker pour créer l'utilisateur Mosquitto :

```bash
docker run --rm -v %cd%:/mosquitto eclipse-mosquitto mosquitto_passwd -c /mosquitto/passwd arduino_user
```

Quand demandé, entrez le password : `secure_password`

Cela crée le fichier `passwd` avec l'utilisateur hashé.

### 3. Vérifier les permissions

Assurez-vous que les certificats et le fichier passwd sont accessibles :

```bash
# Linux/Mac
chmod 644 certs/server.*
chmod 644 passwd

# Windows (via PowerShell)
icacls certs\server.* /grant:r "Authenticated Users":F
icacls passwd /grant:r "Authenticated Users":F
```

### 4. Démarrer les services

```bash
docker compose up -d
```

## Vérification

Testez la connexion TLS :

```bash
# Avec openssl
openssl s_client -connect localhost:8883

# Avec mosquitto_sub (installez mosquitto-client)
mosquitto_sub -h localhost -p 8883 -u arduino_user -P secure_password --cafile certs/server.crt -t "test"
```

## Notes

- Les certificats sont **auto-signés** (fine pour dev/lab, pas pour production)
- Le port **1883** reste ouvert sans TLS (pour backward compatibility)
- Le port **8883** requiert TLS + authentification
- Password par défaut : `secure_password` (à changer en production)

## Dépannage

Si Mosquitto refuse de démarrer :
1. Vérifiez que les certificats existent : `ls -la certs/`
2. Vérifiez que le fichier passwd existe : `ls -la passwd`
3. Vérifiez les logs : `docker logs mosquitto`
