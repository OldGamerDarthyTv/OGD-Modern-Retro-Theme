# Tema OGD Windows 10 con Windhawk (1.7.3.0 ALPHA DEV)

Decisione di Luis (17/12/2026): "la nostra mod deve far diventare come Windows 10 ed avere le mie OGD icone, OGD wallpapers e accortezze varie", con la divisione proposta ("Sì, procedi così").

## Perché così
- **L'app RetroShell guida tutto.** Icone OGD, sfondi OGD, tema piatto, barre dei dischi e prestazioni li applica già lei, con backup e "Rimuovi tutto".
- **Windhawk è il motore** di ciò che solo un mod può cambiare: barra, Start, Esplora file XAML, finestre DWM.
- Mettere icone e sfondi dentro un mod lo renderebbe pesante e senza ripristino sicuro.

## Strade considerate
| Strada | Pro | Contro |
|---|---|---|
| **A. App che configura Windhawk** (scelta) | un pulsante, ripristino identico, riusa tutto | richiede che Luis installi i mod in Windhawk |
| B. Tutto dentro un mod | un solo file | icone e sfondi senza backup; codice enorme in explorer |
| C. Solo script a parte | semplice | niente pulsante nell'app, niente stato |

## Cosa fa la voce "Tema OGD Windows 10 (Windhawk)"
Modulo `Patch/WindhawkTheme.ps1`, azioni Inspect, Install e Rollback.
- **OGD Completo** (`ogd-completo`): lo accende.
- **Start Menu Styler** (`windows-11-start-menu-styler`): tema `Windows10`.
- **Taskbar Styler** (`windows-11-taskbar-styler`): stili `Tools/Theme/Windhawk/OGD-Barra-<variante>.txt`, cioè barra piatta con la linea oro.
- **File Explorer Styler** (`windows-11-file-explorer-styler`): tema "OGD Piatto" (`Windhawk/temi/ogd-esplora.json`).
- **Barra a sinistra** come in Windows 10: `TaskbarAl = 0`.
- **Spegne i mod che si scontrano:**
  - doppioni di OGD Completo: disk-pie-chart, mond-desktop-clock, invisible-borders, win10-colored-borders, taskbar-system-info, micrographics-taskbar-clock;
  - quelli che hanno rotto barra e Start sul PC di Luis: win81-taskbar-recreation, win10-taskbar-on-win11.
- Riavvia Windhawk (`windhawk.exe -restart -tray-only`), così le impostazioni entrano subito.

Il preset **"Tema OGD Windows 10"** nell'app spunta insieme questa voce, il tema piatto, le icone OGD, lo sfondo OGD e le barre dei dischi.

## Regole
- **Non installa mai Windhawk né mod.** Se un mod manca, la voce lo dice ("installa X da Windhawk") e salta solo quella parte.
- **Backup prima di toccare:** tutti i valori di `Settings` e `Disabled` di ogni mod toccato, più `TaskbarAl`. Si salvano una volta sola in `%ProgramData%\OGD\RetroShell\Windhawk\backup.json`.
- **Ripristino identico:** ogni valore torna com'era (nome, tipo, valore). Si cancellano solo i valori e le chiavi creati da noi.
- I nomi con `[ ]` si scrivono e si cancellano con l'API .NET, mai con i comandi del registro di PowerShell, che li leggono come caratteri jolly.
- Le risorse Microsoft (stile `aero.msstyles` di Windows 10) restano fuori: quella è la strada di `Win10Style.ps1` e della prova in VM.

## Lasciato a chi costruisce
- Le varianti chiaro/scuro della barra seguono la scelta chiaro/scuro del tema dell'app (predefinito: OGD).
- Inspect riporta per ogni mod: installato, acceso, applicato da noi.
