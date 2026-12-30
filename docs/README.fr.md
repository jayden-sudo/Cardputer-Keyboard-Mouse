# CardPilot

[English](../README.md) | [简体中文](README.zh-CN.md) | [繁體中文](README.zh-TW.md) | [Italiano](README.it.md) | **Français** | [Português](README.pt.md)

![banner](images/banner.png)

Transformez un **M5Stack Cardputer Adv** en clavier + souris de poche pour n'importe quel
ordinateur, téléphone ou tablette — via **Bluetooth LE** ou **USB-C**.

- ⌨️ **Clavier** — les 56 touches envoient des codes HID standard (fonctionne même dans le BIOS en USB)
- 🖱️ **Souris par inclinaison** — inclinez l'appareil pour déplacer le curseur, grâce à
  l'accéléromètre intégré (curseur aux touches fléchées en secours)
- 📶 **3 emplacements Bluetooth** — restez appairé avec jusqu'à 3 appareils et passez de l'un à l'autre
- ⚙️ **Menu de réglages intégré** — réglages enregistrés sur la carte TF
- Compatible Windows / macOS / Linux / Android / iPadOS / iOS

![work1](images/1.jpeg)
![work2](images/2.jpeg)

## Démarrage rapide

1. **Flashez le firmware** — voir [Flash](#flash).
2. **Bluetooth (par défaut) :** appairez `CardPilot` depuis les réglages
   Bluetooth de votre appareil. Aucun code PIN requis.
3. **Vous préférez l'USB ?** Maintenez **BtnA** ~0,7 s pour ouvrir le menu, choisissez
   *Transport → USB* (l'appareil redémarre), puis branchez un câble USB-C **data**.
4. Tapez ! Appuyez sur **Fn+Espace** pour changer de mode de saisie :
   **Clavier → Souris → Clavier+Souris**.

La barre d'état en haut affiche : l'état de connexion (`OK` / `ADV`), le mode de saisie
(`[KEY]` / `[MOUSE]` / `[K+M]`), `CAPS`, la sensibilité d'inclinaison `S1–S5` et la batterie.

## Modes de saisie

| Mode | Clavier | Curseur |
| :-- | :-- | :-- |
| **Clavier** | toutes les touches tapent | désactivé |
| **Souris** | les touches deviennent des commandes souris | inclinaison — **maintenez une touche pour bouger** (embrayage) |
| **Clavier+Souris** *(par défaut)* | toutes les touches tapent | inclinaison toujours active, en pause pendant la frappe |

### Touches du mode Souris

Disposées comme des flèches sur `; , . /` :

| Touche | Action |
| :-- | :-- |
| `,` / **Entrée** / **BtnA** | bouton gauche |
| `/` | bouton droit |
| `m` | bouton du milieu |
| `;` / `.` | molette haut / bas |
| toute autre touche (maintenue) | embrayage — le curseur ne bouge que tant qu'elle est maintenue |

### Extras du mode Clavier+Souris

| Touche | Action |
| :-- | :-- |
| **BtnA** appui court | clic gauche |
| `Opt` + `,` / `/` / `m` | bouton gauche / droit / du milieu |
| `Opt` + `;` / `.` | molette haut / bas |
| `Opt` tap rapide | un appui de la touche GUI/Win/Cmd |

> Tant qu'elle est maintenue, `Opt` sert de préfixe souris local et n'est **pas**
> envoyée à l'hôte. Pour les combinaisons avec la touche GUI (p. ex. Win+C), utilisez
> le mode **Clavier**, où `Opt` est un modificateur GUI normal.

### Curseur aux touches fléchées

Utilisé lorsque vous choisissez *Cursor source = arrows* dans le menu, ou automatiquement
si le capteur de mouvement est défaillant. Mode Souris uniquement :

| Touche | Action |
| :-- | :-- |
| `;` `,` `.` `/` | haut / gauche / bas / droite (accélère tant qu'elle est maintenue) |
| `j` / `k` | bouton gauche / droit |
| `u` / `n` | molette haut / bas |
| **Entrée** / **BtnA** | bouton gauche |

## Couche Fn

Modificateurs : `Ctrl`, `Shift` (Aa), `Alt`, `Opt` = GUI/Win/Cmd. `Fn` est locale et
n'est jamais envoyée à l'hôte.

| Touche | Couche Fn | | Touche | Couche Fn |
| :-- | :-- | :-- | :-- | :-- |
| `` ` `` | Échap | | `u` | PgUp |
| `1` … `9`, `0` | F1 … F9, F10 | | `i` | Insert |
| `-` / `=` | F11 / F12 | | `p` | PrintScreen |
| Retour arrière | Suppr | | `a` | CapsLock |
| `e` | Fin | | `d` | PgDn |
| `h` | Début | | `;` | ↑ |
| `,` / `.` / `/` | ← / ↓ / → | | Espace | changer de mode de saisie |

Toutes les autres touches tapent le symbole imprimé (disposition US ; la disposition de
l'hôte s'applique).

## Menu de réglages

Maintenez **BtnA** ~0,7 s pour ouvrir/fermer (la saisie vers l'hôte est suspendue tant
que le menu est ouvert). Naviguez avec `;` haut, `.` bas, **Entrée** pour valider,
`` ` `` / **Retour arrière** pour revenir.

| Élément | Effet |
| :-- | :-- |
| **Connexion** | BLE / USB (enregistre et redémarre) |
| **Langue** | Entrée change la langue et enregistre le choix. Le clavier conserve la disposition US. |
| **Profil BLE** | Entrée fait défiler les profils 1 → 2 → 3 → 1. Chacun a sa propre identité Bluetooth. En USB, ce choix s’applique à la prochaine session BLE. |
| **Effacer les liens** (BLE) | supprime les appairages des **3 emplacements** — supprimez aussi l'appareil côté hôtes |
| **Télécommande IR** | Piloter un appareil ou parcourir `/infrared/` sur la carte TF |
| **Dictée Fn+V** | Choisir le raccourci de dictée |
| **Micro USB** | Maintenir Fn+V pour parler |
| **Sensibilité** | vitesse du curseur par inclinaison, 1–5 |
| **Embrayage** | défaut / maintenir pour bouger / maintenir pour figer / toujours actif |
| **Source du curseur** | inclinaison / touches fléchées |
| **Recalibrer** | maintenez immobile votre position neutre préférée pendant ~1 s |
| **Luminosité** | luminosité de l'écran, 20-100 % par pas de 20 % (80 % par défaut) |
| **Orientation** | En mode Auto (par défaut), retournez l’appareil et maintenez-le ainsi 0,4 s pour pivoter l’affichage de 180°. À plat ou sur le côté, il reste inchangé. Normal et Inversé verrouillent l’orientation. |
| **Nom de l'appareil** | fait défiler des préréglages (texte libre : éditez le fichier de réglages) |
| **À propos** | version + backend de réglages |

Les réglages sont stockés dans **`/kbmouse/settings.txt`** sur la carte TF (format
`key=value`, modifiable à la main sans risque), avec repli sur la flash interne en
l'absence de carte.

Après la mise à jour, le nom Bluetooth par défaut devient `CardPilot`. Les noms personnalisés sont conservés.

Par défaut, `language=en`. Autres valeurs `zh-CN`, `zh-TW`, `fr`, `it`, `pt`.

## Télécommande IR

Maintenez **BtnA** et ouvrez **Télécommande IR**. La liste indique le nombre de fichiers intégrés. Avec `;` et `.`, choisissez la bibliothèque, la carte TF ou un des dix profils. Utilisez `,` et `/` pour changer de page et **Entrée** pour ouvrir. Sélectionnez ensuite une commande avec `;` et `.`. Visez le récepteur et appuyez sur **Entrée** pour envoyer ou sur **1–9** pour un envoi direct. **Retour arrière** permet de revenir. **Tab** ouvre les [fichiers `.ir`](../README.md#infrared-remote) de la carte TF. La compatibilité dépend du modèle. L’émetteur fonctionne sans ordinateur et ne permet pas d’apprendre des codes.

**B** ouvre la bibliothèque intégrée. Tapez pour filtrer le dossier. **F** enregistre un fichier intégré comme favori et le rappelle depuis les profils. Curated inclut 2 013 fichiers sources, Standard en inclut 8 859. Vérifiez l’espace dans M5Launcher et choisissez `-app.bin`. Sauvegardez vos données avant d’installer l’image complète Standard à partition applicative unique.

**Dictée Fn+V** est désactivée par défaut. Choisissez Windows (Win+H), Mac/Custom (Ctrl+Maj+D à configurer) ou ChromeOS (Launcher+D). En mode clavier ou combiné, **Fn+V** lance la dictée sur l’hôte, qui utilise son propre microphone.

En mode **Auto**, la connexion USB permet d’estimer le système (Windows, Mac ou Android). Linux peut apparaître comme Android. Vérifiez le bas de l’écran avant de dicter. Le symbole `?` indique qu’aucun raccourci ne sera envoyé. **Fn+C** permet de choisir le système. Le choix est temporaire en USB et mémorisé par profil en Bluetooth.

Le profil Android envoie la touche Dictée (Android 16 et méthode de saisie compatible). Pour utiliser le micro du Cardputer, activez **Micro USB** et confirmez le redémarrage en mode USB. Sélectionnez cette entrée sur l’hôte, puis maintenez **Fn+V** et parlez lorsque **MIC USB** apparaît. Relâchez pour arrêter la capture. Vous pouvez aussi désactiver le raccourci et lancer la dictée manuellement. En Bluetooth, seul le raccourci est transmis.

## Flash

### Images précompilées

Un tag `vX.Y.Z` lance les tests natifs puis la compilation. En cas de succès, les quatre images sont publiées dans [Releases](https://github.com/FelixJI/CardPilot/releases). Le bas des réglages et la page À propos indiquent la version et l’édition. Dans un dépôt Git, `make release` affiche `dev-<révision>`. Pour compiler en local, activez un environnement virtuel Python 3.13 et installez GNU Make et un compilateur C++17.

```bash
python -m pip install -r requirements-build.txt
make test
make release
```

compile les quatre images de distribution dans `release/` :

| Fichier | Comment flasher |
| :-- | :-- |
| `CardPilot-curated-full.bin` | à écrire à l'offset **0x0** avec esptool / M5Burner |
| `CardPilot-standard-full.bin` | à écrire à l'offset **0x0** avec esptool / M5Burner |
| `CardPilot-curated-app.bin` | à copier sur la carte TF et à installer depuis [M5Launcher](https://bmorcelli.github.io/Launcher/) |
| `CardPilot-standard-app.bin` | à copier sur la carte TF et à installer depuis [M5Launcher](https://bmorcelli.github.io/Launcher/) |

```bash
esptool --chip esp32s3 write-flash 0x0 release/CardPilot-curated-full.bin
```

### Compilation depuis les sources (PlatformIO)

```bash
pio run -e cardputer-adv            # build
pio run -e cardputer-adv-standard   # Standard
pio run -e cardputer-adv -t upload  # flash over USB
pio test -e native                  # unit tests (no hardware needed)
```

Si le port USB n'apparaît pas (premier flash / firmware corrompu), passez en mode
téléchargement : éteignez → maintenez **G0/BtnA** → branchez l'USB → relâchez.

**Notes M5Launcher :** les réglages résident sur la carte TF et survivent donc aux
changements de firmware ; les appairages BLE peuvent être perdus lors d'un changement —
réappairez ensuite. Ce firmware ne touche jamais **G5** et n'efface jamais la NVS
entière.

## Astuces et dépannage

- **L'écran s'éteint après 20 s d'inactivité** pour économiser la batterie — une touche,
  un clic ou une inclinaison le rallume aussitôt. La saisie continue de fonctionner écran éteint.
- **Gardez l'appareil immobile ~1 s au démarrage** — il capture la position neutre
  (l'écran affiche *CALIBRATING*). À chaque activation du mouvement du curseur, la
  position de cet instant devient le nouveau centre : le curseur ne dérive jamais tout
  seul.
- **Pointeur souris sur iPhone/iPad :** activez
  **Réglages → Accessibilité → Toucher → AssistiveTouch**. Le clavier fonctionne
  d'emblée.
- **Le Bluetooth ne fonctionne plus après un réappairage ?** Supprimez l'appareil de la
  liste Bluetooth de l'hôte, utilisez *Clear pairing* dans le menu, puis appairez de
  nouveau.
- **Capteur de mouvement non détecté ?** Le firmware bascule automatiquement sur le
  curseur aux touches fléchées et l'indique à l'écran.
- **Sens d'inclinaison inversé sur votre matériel ?** Ajustez `rollSign` / `pitchSign`
  dans `src/core/mouse_engine.h`.
- **Le re-flash fonctionne toujours :** le port USB reste une console série dans les
  deux transports — aucune manipulation du bouton de boot nécessaire. En transport USB,
  l'appareil est un composite `CDC + HID keyboard + HID mouse` et tape dans le
  BIOS/UEFI.

## Remerciements

CardPilot est basé sur [Cardputer-Keyboard-Mouse](https://github.com/jayden-sudo/Cardputer-Keyboard-Mouse), publié par Jayden sous [licence MIT](../LICENSE). FelixJI assure la maintenance de cette version.
