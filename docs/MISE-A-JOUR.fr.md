# FreeLSS 2.0 — notes de mise à jour

## Installation sur un Raspberry Pi OS récent (Bookworm ou Trixie)

1. Flasher **Raspberry Pi OS Lite** avec Raspberry Pi Imager (activer SSH et le Wi-Fi dans les réglages de l'Imager).
2. Vérifier la caméra : `rpicam-hello --list-cameras`
3. Installer :

```
sudo apt update && sudo apt full-upgrade -y
sudo apt install -y git build-essential pkg-config python3 \
    libcamera-dev libmicrohttpd-dev libjpeg-dev libpng-dev libeigen3-dev libssl-dev
git clone https://github.com/hairu/freelss    # ou votre fork avec cette mise à jour
cd freelss
make
sudo make startup
```

4. Ouvrir `http://raspberrypi.local/` (ou l'adresse IP du Pi).

Journal : `journalctl -u freelss -f` — redémarrage : `sudo systemctl restart freelss`.

## Ce qui change

| | Avant (1.22) | Maintenant (2.0) |
|---|---|---|
| Caméra | MMAL / raspistill (supprimés de Raspberry Pi OS) | **libcamera** : caméras v1, v2, v3, HQ, Global Shutter, AI Camera |
| GPIO | wiringPi (abandonné, absent des dépôts) | **/dev/gpiochip** directement, compatible **Pi 5** |
| Numéros de broches | wiringPi | **BCM (GPIOxx)** — conversion automatique des anciens réglages |
| Wi-Fi | wpa_supplicant.conf + ifup/ifdown | **NetworkManager** (`nmcli`) |
| Démarrage | script /etc/init.d | **service systemd** |
| Interface web | pages HTML générées côté serveur, jQuery | application monopage, API JSON, visionneuse three.js récente, **français/anglais**, mode sombre, mobile |

Câblage par défaut : mêmes broches physiques qu'avant (laser droit GPIO24 / broche 18, laser gauche GPIO23 / broche 16, Enable GPIO17 / 11, Step GPIO4 / 7, Direction GPIO18 / 12, éclairage GPIO22 / 15). La page **Matériel** affiche la broche physique correspondant à chaque GPIO.

## Après la mise à jour

* Vérifier le **mode caméra** dans *Profils* (les anciens modes 5 MP / 8 MP sont convertis en « pleine résolution »).
* Refaire la **calibration auto** (page *Caméra*), surtout en cas de changement de module caméra.
* Caméra HQ, Global Shutter ou objectif tiers : renseigner la focale dans *Matériel → Caméra → Forcer la focale*.

## Fonctions retirées

* Mise à jour en ligne (le serveur murobo.com n'existe plus).
* Configuration réseau par clé USB (fichier HTA Windows).
* Réglages mémoire GPU et LED caméra (inutiles avec libcamera).
* Mode rafale des photos (spécifique à MMAL).

## Non testé sur matériel réel

Le code a été compilé et l'interface testée avec une caméra simulée. Les points à vérifier en premier sur le scanner :
la capture libcamera (couleurs : option *Inverser rouge et bleu* si besoin), le sens de rotation du plateau (*Niveau direction*), et la détection des lasers.
