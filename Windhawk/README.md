# Pacchetto mod OGD per Windhawk (1.7.3.0 ALPHA DEV)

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
| `ogd-finestre.wh.cpp` | dwm.exe | invisible-borders, win10-colored-borders (base: disable-rounded-corners, window-border-customizer) | Angoli e bordi di tutte le finestre decisi da DWM: nessun programma viene toccato. |
| `ogd-dischi.wh.cpp` | da fare | disk-pie-chart | Grafico a torta delle proprietà del disco con i colori delle barre OGD. |
| `ogd-desktop.wh.cpp` | da fare | mond-desktop-clock | Orologio sul desktop #OGD. |
| `ogd-barra.wh.cpp` | da fare | taskbar-icon-size, taskbar-dock-animation, taskbar-system-info, micrographics-taskbar-clock | Barra delle applicazioni #OGD. |
| `temi/OGD-Esplora-*.txt` | (Windows 11 File Explorer Styler) | | Tema #OGD per Esplora file. |

Esclusi: `win10-taskbar-on-win11` (funziona solo fino alla 23H2), `win81-taskbar-recreation` (53.000 righe, per ultimo).
