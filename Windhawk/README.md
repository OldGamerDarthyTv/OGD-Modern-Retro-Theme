# Pacchetto mod OGD per Windhawk (2.0.1.10 DEV)

Versioni #OGD di mod di Windhawk scelti da Luis: non copie, ma mod nostri con le nostre funzioni, i colori #OGD e le impostazioni in italiano. Gli autori dei mod da cui partiamo sono citati in ogni file (licenze MIT o GPL-3.0, compatibili con RetroShell, GPL-3.0-or-later).

## Regole del pacchetto
- **Mai nei giochi**: nessun mod OGD usa `@include *`. Ogni mod elenca i processi esatti (dwm.exe, explorer.exe, ...).
- **Un mod per area**, invece di tanti mod che si pestano i piedi.
- Colori #OGD dell'app: fondo `#0B0B0F`/`#121218`, pannelli `#17171F`, linee `#2A2A36`, oro `#E8B84A` (chiaro: `#F4F1EA`, `#FFFFFF`, `#D9D2C2`, oro `#B8860B`).
- Ogni mod si compila con il compilatore di Windhawk: `Tools\Windhawk\Test-Mods.ps1`.
- Si installano in Windhawk con **Crea un nuovo mod**, incollando il file e premendo **Compila**.

## Mod
| File | Processi | Al posto di | Cosa fa |
|---|---|---|---|
| `mods/ogd-finestre.wh.cpp` | dwm.exe | invisible-borders, win10-colored-borders (base: disable-rounded-corners, window-border-customizer) | Angoli squadrati e bordo oro (o grigio, invisibile, a scelta) su tutte le finestre, deciso da DWM: nessun programma viene toccato. |
| `mods/ogd-dischi.wh.cpp` | explorer.exe | disk-pie-chart | Proprietà del disco: anello #OGD con la percentuale (o torta piatta, o torta 3D classica), blu o oro, rosso sotto il 10% libero; legenda con gli stessi colori. |
| `mods/ogd-desktop.wh.cpp` | windhawk.exe (mod strumento, processo suo) | mond-desktop-clock | Orologio #OGD sul desktop con data in italiano e lo spazio vero dei dischi scelti. |
| `mods/ogd-barra.wh.cpp` | explorer.exe (solo il processo della barra) | taskbar-system-info, micrographics-taskbar-clock (idea) | Pannello sulla barra con CPU, RAM e spazio dei dischi, barrette OGD. Non usa simboli interni: va su ogni build. |
| `Patch/Assets/Windhawk/ogd-esplora.json` + `Tools/Windhawk/Tema-Esplora.ps1` | (mod Windows 11 File Explorer Styler) | | Tema "OGD Piatto" per Esplora file: angoli squadrati, schede piatte con linea oro, niente trasparenze. Lo script salva le impostazioni di prima e le rimette identiche. |
| `mods/ogd-spazio.wh.cpp` | explorer.exe | | In basso a destra in ogni finestra di Esplora file: spazio libero del disco che stai guardando, con barretta colorata. |

## OGD Modern Retro Theme (un mod solo, id `ogd-completo`, prima "OGD Completo")
`ogd-completo.wh.cpp` contiene gli otto mod: in dwm.exe parte Finestre, in explorer.exe tutti gli altri (l'orologio qui gira nella barra, non come processo a parte). Ogni parte ha l'interruttore "Attiva questa parte"; cambiare un'impostazione ricarica il mod. **Non si modifica a mano**: si correggono i mod singoli e si rigenera con `node Tools/Windhawk/Unisci-Mod.mjs`.

## Non ancora fatti
- **Grandezza delle icone e animazione della barra** (taskbar-icon-size, taskbar-dock-animation): servono agganci a funzioni interne di `Taskbar.View.dll`, legati alla build. Si fanno solo dopo aver provato OGD Barra.
- Esclusi: `win10-taskbar-on-win11` (funziona solo fino alla 23H2), `win81-taskbar-recreation` (53.000 righe, per ultimo).

## Dove Windhawk salva le impostazioni
`HKLM\SOFTWARE\Windhawk\Engine\Mods\<id>\Settings`, un valore per impostazione; le liste come `nome[0]`, `nome[0].campo`. Attenzione: le parentesi quadre nei nomi sono caratteri jolly per i comandi del registro di PowerShell, quindi si scrive con l'API .NET (vedi `Tema-Esplora.ps1`).

## Verifiche
- `Tools\Windhawk\Test-Mods.ps1`: compila ogni mod con il compilatore di Windhawk (0 avvisi con `-Wall`); con `-LinkDir <cartella>` li collega anche in DLL (le DLL di prova non vengono installate).
- **Non ancora provati dentro Windhawk**: il caricamento reale in dwm.exe ed explorer.exe e i simboli sulla build 26300 li verifica Luis, un mod alla volta.
