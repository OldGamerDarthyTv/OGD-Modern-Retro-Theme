# Progetto: tema "leggero" per Windows 11 in stile app Electron

Stato: **progetto, nessun codice del tema ancora scritto** (16/12/2026).
Riferimento di partenza: `main` = 1.7.2.1 PRE-ALPHA. Versione del rilascio con il tema: **1.7.3.0 ALPHA DEV** (decisa da Luis il 16/12/2026).

## 1. Obiettivo

Dare a Windows 11 lo stesso aspetto dell'app OGD RetroShell (Electron): colori pieni, **opachi**, piatti,
nero e oro o chiaro e caldo, senza vetro né trasparenze. Il tema deve:

- **non spostare niente**: nessuna opzione, menu o pulsante cambia posto; cambiano solo colori e sfondo;
- essere **facoltativo** (una casella nell'app, spenta di base) e **togliersi del tutto** tornando al tema di prima;
- essere **leggero**: niente programmi residenti in più, niente `.msstyles` modificati;
- non allarmare **antivirus e anticheat** (vedi sezione 6).

Il tema prende il posto di **Aero Lite**, tolto del tutto perché non si attivava (vedi il ramo
`rimozione-aero-tema-electron`). Chi aggiorna da 1.7.1.x / 1.7.2.x viene ripulito da `Remove-All.ps1`
(`Undo-AeroLiteLegacy`, anche con `-AeroLiteLegacyOnly` chiamato dal motore).

## 2. Cosa cambia e cosa no

| Cambia | Non cambia |
|---|---|
| Modalità chiara/scura di Windows e delle app | Posizione di menu, pulsanti, barra, Start |
| Colore d'accento (bordi, evidenziazioni, Start, barra se scelto) | Stile visivo di Windows: resta `aero.msstyles` originale (o lo stile di terze parti già attivo) |
| Trasparenze di Windows: **spente** (tutto opaco) | File di sistema: nessuno viene toccato |
| Sfondo del desktop (uno per variante) | Suoni, salvaschermo, icone (le icone restano quelle scelte nell'app) |
| Colore della barra del titolo e del bordo **solo nelle finestre di Esplora file** (DLL, già esistente) | Finestre degli altri programmi |

### Perché niente `.msstyles`

Un vero stile visivo (`.msstyles`) per Windows 11 richiede **UltraUXThemePatcher** (che modifica file di sistema
firmati) e si costruisce partendo dai file `aero.msstyles` di Microsoft, che **non si possono pubblicare** nel repo.
Quindi: solo file `.theme` (formato documentato da Microsoft) più impostazioni documentate del registro.

## 3. Le tre varianti

I colori vengono da `App/renderer/style.css` (variabili `--bg`, `--panel`, `--text`, `--gold`, `--line`, `--muted`).

### Dark (scuro)

| Ruolo | Colore | Variabile in `style.css` |
|---|---|---|
| Fondo | `#0b0b0f` | `--bg` |
| Fondo secondario (barre laterali) | `#121218` | `--bg2` |
| Pannelli / finestre | `#17171f` | `--panel` |
| Pannelli rialzati | `#1e1e28` | `--panel2` |
| Linee / bordi | `#2a2a36` | `--line` |
| Testo | `#f2efe6` | `--text` |
| Testo secondario | `#a39f94` | `--muted` |
| Accento | `#e8b84a` (oro) | `--gold` |

Windows: modalità scura per sistema e app, trasparenze spente, accento oro, barre del titolo **non** colorate
(scure come le finestre), bordo sottile nel colore della linea o d'accento a scelta (opzione già esistente).

### Light (chiaro)

| Ruolo | Colore | Variabile in `style.css` |
|---|---|---|
| Fondo | `#f4f1ea` | `--bg` |
| Fondo secondario | `#ebe6da` | `--bg2` |
| Pannelli / finestre | `#ffffff` | `--panel` |
| Pannelli rialzati | `#f7f3ea` | `--panel2` |
| Linee / bordi | `#d9d2c2` | `--line` |
| Testo | `#1d1a14` | `--text` |
| Testo secondario | `#6d675a` | `--muted` |
| Accento | `#b8860b` (oro scuro, leggibile sul chiaro) | `--gold` (tema chiaro) |

Windows: modalità chiara, trasparenze spente, accento oro scuro, barre del titolo chiare.

### #OGD (nero e oro)

| Ruolo | Colore |
|---|---|
| Fondo, pannelli, barra delle applicazioni | nero `#0b0b0f` (pannelli `#17171f`) |
| Accento | oro `#e8b84a` |
| **Barre del titolo** (finestre di Esplora file, finestra attiva) | **oro `#e8b84a`** con testo `#0b0b0f` |
| Barra del titolo inattiva | `#17171f` con testo `#a39f94` |
| Testo | `#f2efe6` |

Windows: modalità scura, trasparenze spente, accento oro mostrato anche su Start e barra delle applicazioni
(`ColorPrevalence` documentato), barra del titolo oro **solo** nelle finestre di Esplora file tramite la DLL
(`DWMWA_CAPTION_COLOR` / `DWMWA_TEXT_COLOR`, già usati dall'opzione "barra del titolo nel colore d'accento").
Nel nome dei file e delle cartelle si scrive `OGD`, mai `#OGD` (il `#` solo nei testi).

## 4. Come si applica e come si toglie

Si riusa il meccanismo di `Patch/Install-FlatTheme.ps1`, che funziona già così:

1. **Applica**: la prima volta salva il tema attuale in
   `%LOCALAPPDATA%\OGD\RetroShell\FlatTheme\original-theme.json` (tema corrente, stile visivo, sfondo) e non lo
   sovrascrive più; poi scrive i file `.theme` in `%LOCALAPPDATA%\Microsoft\Windows\Themes\OGD RetroShell` (così
   compaiono anche in Impostazioni > Personalizzazione > Temi) e applica quello scelto. Solo utente corrente, niente UAC.
2. **Togli** (`-Action Remove`, anche da "Rimuovi tutto" e dal disinstallatore): rimette il tema salvato e cancella
   i file OGD.

Per il nuovo tema servono (da fare dopo la scelta della versione):

- tre file `.theme` nuovi, per esempio `OGD RetroShell - Electron Dark.theme`, `... Electron Light.theme`,
  `... Electron OGD.theme`: `[VisualStyles]` con lo stile attuale (`-VisualStyle Auto`, come oggi),
  `ColorizationColor` con l'accento della variante, `AutoColorization=0`, `SystemMode`/`AppMode` chiaro o scuro,
  sfondo della variante; niente `[Sounds]` né salvaschermo;
- le impostazioni documentate che il `.theme` non copre (`EnableTransparency=0`, `ColorPrevalence` per la variante
  #OGD), salvate e ripristinate come fanno già `FlatLook.ps1` e `Performance-Patch.ps1` (valore originale salvato
  una volta, rimesso esatto al ripristino);
- per la variante #OGD, i valori della DLL già esistenti (`AccentTitleBar`, `FlatBorderAccent`) più un colore
  del titolo fisso oro: è l'unico pezzo nuovo nella DLL, e solo dentro `explorer.exe`;
- nell'app: una scheda "Tema leggero" con le tre varianti e le anteprime (vedi
  `Docs/BRIEF-IA-GRAFICA-tema-electron.md`).

## 5. Voce a parte: "Pacchetto sfondi 4K (60)"

Il pacchetto di 60 sfondi 4K diventa una **voce separata** nell'app, indipendente dal tema: si può installare il
tema senza sfondi e gli sfondi senza tema.

- **Collezioni**: Originali, Cinematica V2, Minimal, Alto contrasto.
- **Nomi dei file**: `OGD-RetroShell-<collezione>-<nome>-dark.jpg` / `...-light.jpg` (una versione scura e una chiara
  per ogni sfondo; l'Alto contrasto usa anch'esso la coppia chiaro/scuro). Niente `#` nei nomi.
- **Dove sono**: i JPG sono **solo sul PC di Luis**, **non** nel repo. Prima di pubblicarli va deciso come
  distribuirli (dentro l'installatore, o scaricati a parte) e controllato il peso.
- **Come si installano**: come l'"OGD Themes Pack" di oggi (`-ThemesPack` di `Install-FlatTheme.ps1`): cartella in
  `%LOCALAPPDATA%`, ogni sfondo usabile anche da Impostazioni, tutto cancellato da "Rimuovi tutto".

## 6. La DLL: reattività e aiuto al tema senza allarmare antivirus e anticheat

La DLL proxy `dxgi.dll` lavora **solo dentro `C:\Windows\explorer.exe`**, con il crash guard (SafeMode dopo 3 avvii
falliti). Tre strade valutate:

| Strada | Cosa fa | Rischio antivirus / anticheat | Stato |
|---|---|---|---|
| **A** | Solo impostazioni e attributi **documentati** (`DwmSetWindowAttribute`: colori di titolo e bordo, angoli, niente Mica, niente animazioni) sulle finestre di `explorer.exe` | Basso: API pubbliche, nessun aggancio di funzioni di disegno | **scelta** (sempre attiva con il tema) |
| **B** | Come A, più l'**aggancio del disegno del tema** (funzioni di `uxtheme`) **solo dentro `explorer.exe`**, facoltativo, per colorare parti che gli attributi non raggiungono | Medio: un aggancio in un processo di sistema può essere segnalato; resta confinato a `explorer.exe` | **scelta**, facoltativa e **spenta di serie** |
| **C** | Aggancio del disegno del tema in **tutti i processi** | Alto: è il comportamento tipico che antivirus e anticheat bloccano | **scartata** |

Luis ha scelto **A e B** (16/12/2026): A è la base del tema; B è una voce in più, spenta di serie, da accendere solo se le misure prima/dopo (`Patch/Measure-Responsiveness.ps1`) mostrano che serve. In entrambi i casi: niente iniezione in altri processi, niente
servizi, nessun file di sistema toccato, tutto spento se `Enabled=0`.

## 7. Punti aperti

1. ~~Numero di versione~~: deciso, 1.7.3.0 ALPHA DEV.
2. ~~Strada A o B~~: decise entrambe (B facoltativa, spenta di serie).
3. Distribuzione del pacchetto di 60 sfondi: proposta di metterlo nel setup e copiarlo solo se si spunta la voce (+50 MB circa); da confermare con Luis.
4. Anteprime e grafica: da ChatGPT secondo `Docs/BRIEF-IA-GRAFICA-tema-electron.md`.
