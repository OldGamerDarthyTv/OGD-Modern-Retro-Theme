# OGD RetroShell 1.7.3.0 ALPHA DEV - via Aero Lite, si passa ad ALPHA DEV (16/12/2026)

Versione e fase decise dall'utente il 16/12/2026: finisce la fase PRE-ALPHA. **ALPHA DEV** vuol dire alpha ancora in lavorazione: provata solo in parte.

## Cosa cambia
- **Aero Lite tolto del tutto** (non si attivava): file `Shell\src\aero_lite.cpp` e `aero_xaml.cpp`, `Patch\AeroLite.ps1`, la scheda nell'app e le voci del motore. La DLL torna a esportare esattamente le funzioni di `System32\dxgi.dll` (tolte `DllGetClassObject` e `DllCanUnloadNow`, servivano solo ad Aero Lite). Le finestre piatte tornano ad angoli squadrati e senza sfondo, come prima della 1.7.1.0.
- **Chi aggiorna resta pulito:** "Applica" e "Rimuovi tutto" (`Remove-All.ps1 -AeroLiteLegacyOnly`, funzione `Undo-AeroLiteLegacy`) rimettono le trasparenze com'erano prima di Aero Lite e cancellano `AeroLite`, `AeroTint`, `AeroAlpha` in `HKCU\Software\OGD\RetroShell\Shell`. Il setup cancella il vecchio `AeroLite.ps1`.
- **Versione mostrata dall'app:** l'interfaccia ora prende il testo completo dal file `VERSIONE` (prima aggiungeva ".0 PRE-ALPHA" al numero a tre cifre, e la 1.7.2.1 compariva come 1.7.2.0). Gli zip si chiamano `OGD_RetroShell_1.7.3.0_ALPHA-DEV_...`.
- **Pacchetto sfondi 4K (60)**: nuovi sfondi #OGD fatti con ChatGPT, 3840x2160, in 4 collezioni: Originali (10), Cinematica V2 (10, con Orbita e i pianeti), Minimal (5), Alto contrasto (5), ognuno chiaro e scuro. Sono in `Patch\Assets\OGD-Wallpapers-4K`. Nel setup sono la voce **"Pacchetto sfondi 4K"** (circa 48 MB, spuntata di serie): togliendo la spunta non vengono copiati. Nell'app compaiono nel menu dello sfondo, raggruppati per collezione; se il pacchetto non è installato sono grigi con la scritta "non installato". Il tema creato si chiama per esempio "OGD 4K - Cinematica V2 - Orbita scuro" e segue chiaro/scuro come gli altri. Gli 8 sfondi di prima restano, Onde resta il predefinito. "Rimuovi tutto" rimette il tema e lo sfondo di prima, come già faceva.
- **Progetto del nuovo tema leggero in stile Electron** (Dark, Light, #OGD) e brief per la grafica: `Docs\PROGETTO-TEMA-ELECTRON.md`, `Docs\BRIEF-IA-GRAFICA-tema-electron.md`. Il tema non è ancora costruito.

## Numeri di versione
`VERSIONE`, motore, DLL (`CMakeLists.txt`, `version.rc`, `dllmain.cpp`, `Update-ShellManifest.ps1`, `shell-manifest.json`), moduli `Patch\*.ps1`, `RIAVVIA-ESPLORA-RISORSE.cmd`, `OgdStyleTool.csproj`, `Prova-Tema-810.ps1`, interfaccia 1.7.3, testi (LEGGIMI, README, schermata iniziale). OGD Start resta 1.5.1.0 (componente con numero suo).

## Da provare (utente)
1. Installare il setup 1.7.3.0 e controllare che l'app e la schermata iniziale indichino "1.7.3.0 ALPHA DEV".
2. Su un PC che aveva Aero Lite acceso: dopo l'aggiornamento premere "Applica"; trasparenze come prima e nessun valore Aero nel registro.
3. Finestre di Esplora file piatte: angoli squadrati, niente Mica.
4. Nel setup lasciare spuntato "Pacchetto sfondi 4K"; nell'app scegliere uno sfondo 4K (es. Cinematica V2 → Orbita), Applica, controllare sfondo chiaro e scuro; poi "Rimuovi tutto".
