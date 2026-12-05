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

## Calibration : méthode qui fonctionne

1. **Matériel → Unité de longueur → Millimètres** et enregistrer *avant* de saisir les distances
   (l'unité par défaut est le pouce : 265 saisi en pouces = 6,7 m, et le scan est vide).
2. **Matériel → Orientation de l'image** : test de la main posée côté droit du plateau
   (vu de derrière la caméra), elle doit apparaître à droite de l'image.
3. Saisir les mesures réelles :
   - hauteur caméra (Y) : du plateau au centre de l'objectif ;
   - distance caméra (Z) : de l'axe du plateau à l'avant de l'objectif ;
   - laser droit X / laser gauche X (négatif) : écart horizontal avec l'objectif.
4. **Ne pas lancer « Calibration auto » si les deux lignes laser se confondent sur l'axe**
   (image de débogage n° 5) : le point de croisement est alors indéterminé et elle calcule
   des distances fausses (objets 2 à 3 fois trop étroits). Elle écrase les valeurs saisies.
5. « Corriger l'alignement des lasers » en pleine résolution (profil photo 3280 × 2464).
6. Contrôler avec un objet connu (mug, canette) : si le diamètre est trop petit, Z est
   sous-estimé ou les X des lasers surestimés ; s'il est trop grand, l'inverse.

Profils conseillés (caméra v2) : *Calibration* = photo 3280 × 2464,
*Scan* = vidéo 1640 × 1232. La calibration est en mm, valable pour toutes les résolutions.

## Fonctions retirées

* Mise à jour en ligne (le serveur murobo.com n'existe plus).
* Configuration réseau par clé USB (fichier HTA Windows).
* Réglages mémoire GPU et LED caméra (inutiles avec libcamera).
* Mode rafale des photos (spécifique à MMAL).

## État

Testé sur Raspberry Pi avec caméra v2 (IMX219) sous Raspberry Pi OS récent (libcamera 0.8) :
compilation, capture, lasers, plateau, images de débogage et scan d'un mug.
