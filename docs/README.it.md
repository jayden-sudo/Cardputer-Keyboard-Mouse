# CardPilot

[English](../README.md) | [简体中文](README.zh-CN.md) | [繁體中文](README.zh-TW.md) | **Italiano** | [Français](README.fr.md) | [Português](README.pt.md)

![banner](images/banner.png)

Trasforma un **M5Stack Cardputer Adv** in una tastiera + mouse tascabile per qualsiasi computer,
telefono o tablet — via **Bluetooth LE** o **USB-C**.

- ⌨️ **Tastiera** — tutti i 56 tasti inviano keycode HID standard (funziona persino nel BIOS via USB)
- 🖱️ **Mouse a inclinazione** — inclina il dispositivo per muovere il cursore, grazie
  all'accelerometro integrato (cursore con tasti freccia come fallback)
- 📶 **3 slot Bluetooth** — resta associato fino a 3 dispositivi e passa dall'uno all'altro
- ⚙️ **Menu impostazioni sul dispositivo** — impostazioni salvate sulla scheda TF
- Compatibile con Windows / macOS / Linux / Android / iPadOS / iOS

![work1](images/1.jpeg)
![work2](images/2.jpeg)

## Avvio rapido

1. **Flasha il firmware** — vedi [Flash](#flash).
2. **Bluetooth (default):** associa `CardPilot` dalle impostazioni
   Bluetooth del tuo dispositivo. Nessun PIN richiesto.
3. **Preferisci l'USB?** Tieni premuto **BtnA** per ~0,7 s per aprire il menu, scegli
   *Transport → USB* (il dispositivo si riavvia), poi collega un cavo USB-C **dati**.
4. Inizia a scrivere. Premi **Fn+Spazio** per cambiare modalità di input:
   **Tastiera → Mouse → Tastiera+Mouse**.

La barra di stato in alto mostra: stato della connessione (`OK` / `ADV`), modalità di input
(`[KEY]` / `[MOUSE]` / `[K+M]`), `CAPS`, sensibilità dell'inclinazione `S1–S5` e batteria.

## Modalità di input

| Modalità | Tastiera | Cursore |
| :-- | :-- | :-- |
| **Tastiera** | tutti i tasti scrivono | spento |
| **Mouse** | i tasti diventano controlli del mouse | inclina per muovere — **tieni premuto un tasto qualsiasi per muovere** (frizione) |
| **Tastiera+Mouse** *(default)* | tutti i tasti scrivono | inclinazione sempre attiva, in pausa mentre scrivi |

### Tasti in modalità Mouse

Disposti come i tasti freccia su `; , . /`:

| Tasto | Azione |
| :-- | :-- |
| `,` / **Invio** / **BtnA** | pulsante sinistro |
| `/` | pulsante destro |
| `m` | pulsante centrale |
| `;` / `.` | rotella su / giù |
| qualsiasi altro tasto (tenuto premuto) | frizione — il cursore si muove solo finché è premuto |

### Extra della modalità Tastiera+Mouse

| Tasto | Azione |
| :-- | :-- |
| **BtnA** pressione breve | clic sinistro |
| `Opt` + `,` / `/` / `m` | pulsante sinistro / destro / centrale |
| `Opt` + `;` / `.` | rotella su / giù |
| `Opt` tocco rapido | un tocco del tasto GUI/Win/Cmd |

> Mentre è tenuto premuto, `Opt` funge da prefisso mouse locale e **non** viene inviato all'host.
> Per le combinazioni con il tasto GUI (es. Win+C) usa la modalità **Tastiera**, dove `Opt`
> è un normale modificatore GUI.

### Cursore con tasti freccia

Usato quando imposti *Cursor source = arrows* nel menu, o automaticamente se il
sensore di movimento non funziona. Solo in modalità Mouse:

| Tasto | Azione |
| :-- | :-- |
| `;` `,` `.` `/` | muove su / sinistra / giù / destra (accelera tenendolo premuto) |
| `j` / `k` | pulsante sinistro / destro |
| `u` / `n` | rotella su / giù |
| **Invio** / **BtnA** | pulsante sinistro |

## Livello Fn

Modificatori: `Ctrl`, `Shift` (Aa), `Alt`, `Opt` = GUI/Win/Cmd. `Fn` è locale e
non viene mai inviato all'host.

| Tasto | Livello Fn | | Tasto | Livello Fn |
| :-- | :-- | :-- | :-- | :-- |
| `` ` `` | Esc | | `u` | PgSu |
| `1` … `9`, `0` | F1 … F9, F10 | | `i` | Ins |
| `-` / `=` | F11 / F12 | | `p` | Stamp |
| Backspace | Canc | | `a` | BlocMaiusc |
| `e` | Fine | | `d` | PgGiù |
| `h` | Home | | `;` | ↑ |
| `,` / `.` / `/` | ← / ↓ / → | | Spazio | cambia modalità di input |

Tutti gli altri tasti scrivono il simbolo stampato (layout US; si applica il layout dell'host).

## Menu impostazioni

Tieni premuto **BtnA** per ~0,7 s per aprirlo/chiuderlo (l'input verso l'host è in pausa mentre è aperto).
Naviga con `;` su, `.` giù, **Invio** per selezionare, `` ` `` / **Backspace** per tornare indietro.

| Voce | Cosa fa |
| :-- | :-- |
| **Connessione** | BLE / USB (salva e riavvia) |
| **Lingua** | Invio cambia la lingua e salva la scelta. La tastiera mantiene il layout US. |
| **Profilo BLE** | Premi Invio per passare da un profilo all’altro (1 → 2 → 3 → 1). Ogni profilo ha una propria identità Bluetooth. In USB scegli il profilo per la prossima sessione BLE. |
| **Elimina legami** (BLE) | rimuove i bond di **tutti e 3 gli slot** — rimuovi il dispositivo anche sugli host |
| **Telecomando IR** | Controlla un apparecchio o sfoglia `/infrared/` sulla scheda TF |
| **Dettatura Fn+V** | Seleziona la scorciatoia per la dettatura |
| **Microfono USB** | Tieni premuto Fn+V per parlare |
| **Sensibilità** | velocità del cursore a inclinazione, 1–5 |
| **Frizione** | default / hold-to-move / hold-to-freeze / always-on |
| **Sorgente cursore** | inclinazione / tasti freccia |
| **Ricalibra** | mantieni ferma la posa neutra preferita per ~1 s |
| **Luminosità** | retroilluminazione dello schermo, 20-100% a passi del 20% (predefinito 80%) |
| **Orientamento** | In modalità Auto (predefinita), capovolgi il dispositivo e tienilo fermo per 0,4 s per ruotare lo schermo di 180°. In piano o di lato mantiene l’orientamento. Normale e Capovolto lo bloccano. |
| **Nome dispositivo** | cicla tra i preset (testo libero: modifica il file delle impostazioni) |
| **Informazioni** | versione + backend delle impostazioni |

Le impostazioni sono salvate in **`/kbmouse/settings.txt`** sulla scheda TF (semplice
`key=value`, modificabile a mano senza rischi), con fallback sulla flash interna quando
la scheda non è presente.

Dopo l’aggiornamento, il nome Bluetooth predefinito diventa `CardPilot`. I nomi personalizzati vengono mantenuti.

Valore predefinito `language=en`. Altri valori `zh-CN`, `zh-TW`, `fr`, `it`, `pt`.

## Telecomando IR

Tieni premuto **BtnA** e scegli **Telecomando IR**. L’elenco indica il totale dei file integrati. Con `;` e `.` scegli la libreria, la scheda TF o uno dei dieci profili. Usa `,` e `/` per cambiare pagina e **Invio** per aprire. Seleziona il comando con `;` e `.`. Punta verso il ricevitore e premi **Invio** per trasmettere o **1–9** per inviare direttamente il comando numerato. **Backspace** torna indietro. **Tab** apre i [file `.ir`](../README.md#infrared-remote) sulla scheda TF. La compatibilità varia in base al modello. Il trasmettitore funziona senza computer e non può apprendere codici.

Premi **B** per la libreria integrata e digita per filtrare la cartella. **F** salva un file integrato come preferito e lo richiama dai profili. Curated include 2.013 file sorgente, Standard 8.859. Verifica lo spazio in M5Launcher e usa `-app.bin`. Fai un backup prima di installare l’immagine completa Standard con una sola partizione applicativa.

**Dettatura Fn+V** è disattivata per impostazione predefinita. Scegli Windows (Win+H), Mac/Custom (Ctrl+Maiusc+D da configurare) o ChromeOS (Launcher+D). In modalità tastiera o combinata, **Fn+V** avvia la dettatura sul dispositivo collegato usando il suo microfono.

In modalità **Auto**, il dispositivo prova a riconoscere Windows, Mac o Android via USB. Linux può apparire come Android. Controlla la parte inferiore dello schermo. Con `?` non viene inviata alcuna scorciatoia. **Fn+C** seleziona il sistema per la sessione USB o lo memorizza per il profilo Bluetooth corrente.

Il profilo Android invia il tasto Dettatura (Android 16 e metodo di inserimento compatibile). Per usare il microfono del Cardputer, abilita **Microfono USB** e conferma il riavvio in modalità USB. Seleziona questo ingresso sul dispositivo, tieni premuto **Fn+V** e parla quando appare **MIC USB**. Rilascia per interrompere la registrazione. Puoi anche disabilitare la scorciatoia e avviare la dettatura manualmente. Il Bluetooth invia solo la scorciatoia.

## Flash

### Immagini pre-compilate

Un tag `vX.Y.Z` avvia i test nativi e la compilazione. Se entrambi riescono, le quattro immagini vengono pubblicate in [Releases](https://github.com/FelixJI/CardPilot/releases). La versione e l’edizione appaiono in fondo alle impostazioni e nella schermata Informazioni. In un repository Git, `make release` mostra `dev-<revisione>`. Per compilare in locale, attiva un ambiente virtuale Python 3.13 e installa GNU Make e un compilatore C++17.

```bash
python -m pip install -r requirements-build.txt
make test
make release
```

compila le quattro immagini di distribuzione in `release/`:

| File | Come flasharla |
| :-- | :-- |
| `CardPilot-curated-full.bin` | da scrivere all'offset **0x0** con esptool / M5Burner |
| `CardPilot-standard-full.bin` | da scrivere all'offset **0x0** con esptool / M5Burner |
| `CardPilot-curated-app.bin` | da copiare sulla scheda TF e installare da [M5Launcher](https://bmorcelli.github.io/Launcher/) |
| `CardPilot-standard-app.bin` | da copiare sulla scheda TF e installare da [M5Launcher](https://bmorcelli.github.io/Launcher/) |

```bash
esptool --chip esp32s3 write-flash 0x0 release/CardPilot-curated-full.bin
```

### Compilazione dai sorgenti (PlatformIO)

```bash
pio run -e cardputer-adv            # build
pio run -e cardputer-adv-standard   # Standard
pio run -e cardputer-adv -t upload  # flash over USB
pio test -e native                  # unit tests (no hardware needed)
```

Se la porta USB non compare (primo flash / firmware corrotto), entra in modalità
download: spegni → tieni premuto **G0/BtnA** → collega l'USB → rilascia.

**Note su M5Launcher:** le impostazioni risiedono sulla scheda TF, quindi sopravvivono al
cambio di firmware; le associazioni BLE possono andare perse nel passaggio — riesegui
l'associazione in seguito. Questo firmware non tocca mai **G5** e non cancella mai l'intera NVS.

## Consigli e risoluzione dei problemi

- **Lo schermo si spegne dopo 20 s di inattività** per risparmiare batteria — qualsiasi
  tasto, clic o inclinazione lo riaccende subito. L'input continua a funzionare a schermo spento.
- **Tieni fermo il dispositivo per ~1 s all'avvio** — cattura la posa neutra
  (lo schermo mostra *CALIBRATING*). Ogni volta che il movimento del cursore si attiva,
  la posa di quel momento diventa il nuovo centro, così il cursore non deriva mai da solo.
- **Puntatore del mouse su iPhone/iPad:** attiva
  **Impostazioni → Accessibilità → Tocco → AssistiveTouch**. La tastiera funziona
  senza configurazione.
- **Il Bluetooth ha smesso di funzionare dopo una nuova associazione?** Rimuovi il dispositivo
  dall'elenco Bluetooth dell'host, usa *Clear pairing* nel menu e associa di nuovo.
- **Sensore di movimento non rilevato?** Il firmware passa automaticamente al cursore
  con tasti freccia e lo segnala sullo schermo.
- **Direzione dell'inclinazione invertita sul tuo hardware?** Regola `rollSign` / `pitchSign`
  in `src/core/mouse_engine.h`.
- **Il re-flash funziona sempre:** la porta USB resta una console seriale in entrambi
  i transport — nessuna manovra col pulsante di boot. In transport USB il dispositivo è
  un composito `CDC + HID keyboard + HID mouse` e scrive nel BIOS/UEFI.

## Ringraziamenti

CardPilot si basa su [Cardputer-Keyboard-Mouse](https://github.com/jayden-sudo/Cardputer-Keyboard-Mouse), pubblicato da Jayden con [licenza MIT](../LICENSE). FelixJI cura lo sviluppo di questa versione.
