# Skin #OGD su Windhawk (1.7.3.0 ALPHA DEV, progetto)

## Perché
Il tema attuale di RetroShell cambia sfondi, colori e icone, ma non il disegno di Windows 11: Start, barra, Esplora file e Impostazioni sono XAML e ignorano i `.msstyles`, e i `.msstyles` non firmati da Microsoft vengono rifiutati. WindowBlinds 11 ci riesce entrando con un suo motore in ogni programma, ma su questo PC ESET lo blocca e comunque non è una strada adatta a un PC da gioco. Luis vuole un'app che cambi "tutto l'aspetto" e che funzioni: decisione del 17/12/2026, **tutto finisce su Windhawk**.

## Strade considerate
- **A: motore nostro in ogni processo** (come WindowBlinds): scartata. Anticheat e antivirus, rischio di crash nei giochi.
- **B: nostro `.msstyles` + SecureUxTheme + XAML nostro**: valida, ma due motori diversi da installare (SecureUxTheme dichiara il supporto fino alla 24H2).
- **C: tutto su Windhawk** (scelta): un solo motore open source (GPL-3.0), già installato da Luis, con i mod ufficiali:
  - `uxtheme-hook` (MIT): fa accettare gli stili non firmati in winlogon, logonui, explorer, Impostazioni e rundll32. Nessun file di sistema modificato.
  - `windows-11-taskbar-styler` (explorer.exe), `windows-11-start-menu-styler` (Start e ricerca), `windows-11-file-explorer-styler` (explorer.exe), `windows-11-settings-styler` (SystemSettings.exe), `windows-11-notification-center-styler` (ShellExperienceHost/ShellHost). Tutti GPL-3.0: entrano solo in quei processi, mai nei giochi.

## Come è fatta una skin #OGD
1. **Stile `.msstyles`** per le finestre classiche di tutti i programmi: costruito sul PC dell'utente da OgdStyleTool partendo dallo stile del suo Windows (le risorse Microsoft non si pubblicano mai). Dalla 1.7.3.0 lo strumento aggiunge la **coda della firma** (16 byte: magic `0x84692426`, 128, dimensione del file), senza la quale Windows rifiuta lo stile prima ancora della verifica che il mod `uxtheme-hook` fa riuscire. Formato riscritto da noi studiando SecureUxTheme (LGPL-2.1), nessun codice copiato.
2. **Temi XAML** per barra, Start (e poi Esplora file, Impostazioni, Centro notifiche): testo nel formato `controlStyles` dei mod styler. Primi file in `Tools/Theme/Windhawk/` (scuro, chiaro, OGD), solo bersagli presi dalle guide ufficiali.
3. **DLL RetroShell** (strade A e B della 1.7.3.0): cornici, angoli e bordi DWM, solo in explorer.exe.
4. **Sfondi e icone**: quelli che l'app ha già (compreso il Pacchetto 4K).

## Passi
1. **Prova in VM (ora)**: pacchetto `Prova-Skin-Windhawk` creato da `Tools/Theme/Prova/Crea-Pacchetto-Prova.ps1`. Luis installa Windhawk e i mod nella VM, poi prova lo stile 8/10 e i temi di barra e Start, con le foto in Risultati.
2. **Grafica**: ChatGPT disegna le skin (brief in `AI Branis`), noi le traduciamo in ricetta dello stile + temi XAML.
3. **Integrazione nell'app**: voce "Skin #OGD" che controlla Windhawk e i mod, scrive le impostazioni dei mod e applica lo stile. **Da verificare prima**: dove Windhawk salva mod e impostazioni (non documentato; su questo PC `windhawk.ini` indica `HKLM\SOFTWARE\Windhawk` e `%ProgramData%\Windhawk`). Finché non è verificato, le impostazioni si incollano a mano.
4. Windhawk e i mod non vengono mai scaricati o installati dall'app: li installa l'utente.

## Da sapere
- Il mod `uxtheme-hook` chiede di includere `winlogon.exe` e `logonui.exe` nella lista dei processi di Windhawk (impostazioni avanzate).
- ESET potrebbe segnalare Windhawk come ha fatto con WindowBlinds: da verificare nella VM e poi sul PC.
- Compatibilità con la build 26300 (26H2): da verificare, nessuna pagina ufficiale la dichiara.
