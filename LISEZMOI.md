# Generals Heure H dans le navigateur, avec des ajouts

*[English version: README.md](README.md)*

Command & Conquer Generals : Heure H dans une page web, sur ordinateur et téléphone, avec un mode survie sans fin, le pilotage des unités en vue intérieure, une base partagée à plusieurs, une carte tactique sur le téléphone, etc.

**Le jeu n'est pas fourni.** Il vous faut votre propre copie. Projet de fans non officiel, ni approuvé ni pris en charge par Electronic Arts.

## 1. Installer le jeu d'origine

| | |
|---|---|
| **Jeu** | Command & Conquer Generals **et** son extension Heure H (Zero Hour) |
| **Version** | Heure H **1.04** (avec Generals **1.08**), les derniers correctifs officiels |
| **Où** | Steam ou l'application EA ; les disques d'origine marchent aussi, une fois mis à jour vers ces versions |
| **Mods** | Aucun : des fichiers non modifiés |

Sous Windows, installez le jeu, lancez-le une fois, puis repérez le dossier **Command & Conquer Generals - Zero Hour**. Sur Steam : clic droit sur le jeu, *Gérer*, *Parcourir les fichiers locaux*.

Il doit contenir :

```
Command & Conquer Generals - Zero Hour/
├── INIZH.big, W3DZH.big, TexturesZH.big ...   l'extension
├── Data/
└── ZH_Generals/                                le jeu de base
    └── INI.big, W3D.big, Textures.big ...
```

Les éditions numériques ont déjà `ZH_Generals`. S'il manque (disques), créez-le et copiez-y les fichiers `.big` du dossier de Generals.

Seule l'édition numérique française a été jouée par l'auteur. Les autres langues devraient marcher, mais ne sont pas testées.

## 2. Jouer

Il faut [Python](https://www.python.org/downloads/) 3.8 ou plus récent, et Chrome, Edge ou Firefox à jour. Prévoyez environ 2,5 Go libres pour la copie du jeu gardée par le navigateur.

1. Téléchargez ce dépôt (bouton vert **Code**, **Download ZIP**) et décompressez-le.
2. Lancez le serveur avec le chemin de votre jeu :

   ```
   python3 play/server.py --game "C:\chemin\vers\Command & Conquer Generals - Zero Hour"
   ```

   Sous Windows, tapez `py` au lieu de `python3`.
3. Ouvrez <http://localhost:8000/>, installez le jeu dans le navigateur, puis jouez.

### Sur un téléphone ou à plusieurs

Les navigateurs refusent WebGPU sur une adresse `http://` autre que localhost : les autres appareils ont besoin de https. Le plus simple est [mkcert](https://github.com/FiloSottile/mkcert), avec l'adresse de votre ordinateur sur votre réseau :

```
mkcert -install
mkcert -cert-file cert.pem -key-file key.pem localhost 192.168.1.20
python3 play/server.py --game "..." --lan --cert cert.pem --key key.pem
```

Installez le certificat racine de mkcert sur chaque appareil (voir sa documentation), puis ouvrez-y `https://192.168.1.20:8000/`. De 2 à 4 appareils peuvent jouer ensemble. Tous doivent avoir la même version de ce dépôt : rechargez la page partout après une mise à jour.

> **Ne mettez pas ce serveur sur Internet.** Il n'a pas de mot de passe et distribuerait les fichiers de votre jeu.

**Pour partager une base :** choisissez *Observateur* comme camp dans le salon, puis touchez *Rejoindre* une fois la partie lancée.

Si l'image est bizarre, ajoutez `?ancien` à l'adresse pour revenir à l'ancien affichage.

## 3. Modifier le code

Voir [build/README.md](build/README.md) (en anglais). Les ajouts sont listés dans [CHANGES.md](CHANGES.md).

## Licence

GPL-3.0 avec les conditions supplémentaires d'Electronic Arts : voir [LICENSE.md](LICENSE.md). Si vous partagez une version modifiée, partagez aussi son code source. Les auteurs d'origine sont cités dans [README.md](README.md#licence-and-credits).
