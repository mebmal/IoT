# Script pour générer les certificats TLS auto-signés pour Mosquitto
# À exécuter depuis le dossier mosquitto/ : .\setup_tls.ps1

# Vérifier si OpenSSL est installé
if (-not (Get-Command openssl -ErrorAction SilentlyContinue)) {
    Write-Host "Erreur : OpenSSL n'est pas installé. Installez-le avant de continuer." -ForegroundColor Red
    exit 1
}

Write-Host "Génération du certificat TLS auto-signé..." -ForegroundColor Green

# Dossier des certificats
$certPath = "$PSScriptRoot\certs"

# Créer le dossier s'il n'existe pas
if (-not (Test-Path $certPath)) {
    Write-Host "Création du dossier certs..." -ForegroundColor Yellow
    New-Item -ItemType Directory -Path $certPath | Out-Null
}

$key = "$certPath\server.key"
$cert = "$certPath\server.crt"

# Génération du certificat auto-signé (valide 365 jours)
openssl req -new -x509 -days 365 -nodes `
    -out $cert `
    -keyout $key `
    -subj "/C=FR/ST=France/L=Local/O=IoT/CN=mosquitto"

if ($LASTEXITCODE -eq 0) {
    Write-Host "✓ Certificat généré : $cert" -ForegroundColor Green
    Write-Host "✓ Clé privée générée : $key" -ForegroundColor Green
} else {
    Write-Host "Erreur lors de la génération du certificat." -ForegroundColor Red
    exit 1
}

Write-Host "`nGénération du fichier de passwords Mosquitto..." -ForegroundColor Green

Write-Host "Vous devez créer le fichier passwd manuellement avec :" -ForegroundColor Yellow
Write-Host "  docker run --rm -v ${PSScriptRoot}:/mosquitto eclipse-mosquitto mosquitto_passwd -c /mosquitto/passwd arduino_user" -ForegroundColor Cyan

Write-Host "`nMot de passe par défaut (à modifier) : secure_password" -ForegroundColor Yellow
Write-Host "`nEnsuite, lancez : docker compose up -d" -ForegroundColor Green