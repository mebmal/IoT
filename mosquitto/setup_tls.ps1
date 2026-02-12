<#
  Script pour générer les certificats TLS auto-signés pour Mosquitto
  Génère un certificat avec Subject Alternative Name (IP) pour permettre
  la connexion TLS depuis des clients utilisant l'adresse IP.

  Usage :
    Ouvrir PowerShell en administrateur et exécuter depuis le dossier mosquitto :
      .\setup_tls.ps1 -IP 10.234.159.242

  Le script supprime les anciens fichiers `server.crt` / `server.key` avant
  de créer les nouveaux.
#>

param(
    [Parameter(Mandatory=$false)]
    [string]$IP = "10.234.159.242"
)

# Vérifier si OpenSSL est installé
if (-not (Get-Command openssl -ErrorAction SilentlyContinue)) {
    Write-Host "Erreur : OpenSSL n'est pas installé. Installez-le avant de continuer." -ForegroundColor Red
    exit 1
}

Write-Host "Génération du certificat TLS auto-signé avec SAN IP=$IP..." -ForegroundColor Green

# Dossier des certificats
$certPath = "$PSScriptRoot\certs"

# Créer le dossier s'il n'existe pas
if (-not (Test-Path $certPath)) {
    Write-Host "Création du dossier certs..." -ForegroundColor Yellow
    New-Item -ItemType Directory -Path $certPath | Out-Null
}

$key = "$certPath\server.key"
$cert = "$certPath\server.crt"
$csr  = "$certPath\server.csr"
$sanConf = "$certPath\san.cnf"

# Supprimer les anciens certificats/clefs si présents
foreach ($f in @($key, $cert, $csr, $sanConf)) {
    if (Test-Path $f) {
        Remove-Item $f -Force
        Write-Host "Supprimé : $f" -ForegroundColor Yellow
    }
}

# Générer un fichier de configuration OpenSSL avec SAN IP
$sanCfgContent = @"
[ req ]
default_bits       = 2048
prompt             = no
default_md         = sha256
distinguished_name = dn
req_extensions     = req_ext

[ dn ]
C  = FR
ST = France
L  = Local
O  = IoT
CN = $IP

[ req_ext ]
subjectAltName = @alt_names

[ alt_names ]
IP.1 = $IP
"@

Set-Content -Path $sanConf -Value $sanCfgContent -Encoding ASCII

# Génération de la clé privée et du CSR
openssl req -new -nodes -out "$csr" -newkey rsa:2048 -keyout "$key" -config "$sanConf"
if ($LASTEXITCODE -ne 0) { Write-Host "Erreur: openssl req a échoué" -ForegroundColor Red; exit 1 }

# Signer le CSR pour obtenir un certificat auto-signé incluant les extensions SAN
# Forcer l'algorithme de signature à SHA256 (évite RSA-PSS qui peut être incompatible
# avec certaines stacks TLS embarquées)
openssl x509 -req -in "$csr" -signkey "$key" -out "$cert" -days 365 -sha256 -extensions req_ext -extfile "$sanConf"
if ($LASTEXITCODE -ne 0) { Write-Host "Erreur: openssl x509 a échoué" -ForegroundColor Red; exit 1 }

Remove-Item "$csr" -ErrorAction SilentlyContinue

Write-Host "\n✓ Certificat généré : $cert" -ForegroundColor Green
Write-Host "✓ Clé privée générée : $key" -ForegroundColor Green

Write-Host "\nPour créer le fichier de mot de passe MQTT (si nécessaire) :" -ForegroundColor Green
Write-Host "  docker run --rm -v ${PSScriptRoot}:/mosquitto eclipse-mosquitto mosquitto_passwd -c /mosquitto/passwd arduino_user" -ForegroundColor Cyan
Write-Host "Mot de passe par défaut (à modifier) : secure_password" -ForegroundColor Yellow
Write-Host "\nEnsuite, redémarrez les services :" -ForegroundColor Green
Write-Host "  docker compose down && docker compose up -d" -ForegroundColor Cyan