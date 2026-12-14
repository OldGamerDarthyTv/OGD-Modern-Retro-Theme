# OGD RetroShell 1.7.1.2 PRE-ALPHA - strumenti del tema sperimentale "OGD Retro 8/10" (13/12/2026)

Versione decisa dall'utente il 13/12/2026. Parte dalla 1.7.1.1 (10/12), che resta intatta come backup. **L'app, il motore, la DLL e i moduli `Patch` funzionano come nella 1.7.1.1**: è cambiato solo il numero di versione. Le novità sono negli strumenti per il tema sperimentale, che non fanno parte dell'app installata.

## Novità: tema sperimentale "OGD Retro 8/10" (strumenti, non nell'app)
- `Tools\Theme\OgdStyleTool`, strumento C# .NET 11 per gli stili `.msstyles`:
  - `estrai`, `ricostruisci`, `confronta` e `info` (fase 1);
  - `catalogo`: classi, parti, stati e proprietà dello stile, con le immagini usate e un'anteprima HTML (fase 2);
  - `ricetta`: applica una ricetta JSON a una copia dello stile di Windows (fase 3);
  - `ricetta-numerica`: traduce la ricetta in soli numeri, per usarla senza il Windows SDK (fase 4).
- `Tools\Theme\Ricette\OGD-Retro-810.json`, gruppo 1: pulsanti piatti con bordo, caselle e radio ridisegnate, in chiaro e in scuro.
- `Tools\Theme\Prova\`, pacchetto di prova per VM o Windows Sandbox:
  - `Crea-Pacchetto-Prova.ps1`;
  - `Prova-Tema-810.ps1`, con installazione nella cartella nostra, salvataggio del tema attuale, ripristino automatico e foto dei controlli;
  - menu numerato `PROVA-TEMA-810.cmd`.
- Lo stile che ne esce viene costruito sul PC partendo da quello di Windows e contiene risorse Microsoft: **non si distribuisce**, e il pacchetto di prova si crea fuori dalla cartella del progetto.
- Dettagli e verifiche in `Docs\PROGETTO-TEMA-PIATTO-SPERIMENTALE.md`.

## Numeri di versione
`VERSIONE`, motore (`OGD.RetroShell.Engine.csproj`, `Program.cs`), DLL (`Shell\CMakeLists.txt`, `version.rc`, `dllmain.cpp`, `Update-ShellManifest.ps1`, `Patch\Shell\shell-manifest.json`), moduli `Patch\*.ps1`, `New-RestorePoint.ps1`, `RIAVVIA-ESPLORA-RISORSE.cmd`, `OgdStyleTool.csproj`, `Prova-Tema-810.ps1`.

## Invariato rispetto alla 1.7.1.1
- Tutte le correzioni della 1.7.1.1 (Cestino, Aero Lite, vetro della barra con `aero_xaml.cpp`): vedi `Docs\CHANGELOG-1.7.1.1.md`.
- Ancora da provare a schermo: il vetro di Aero Lite sulla barra. Il tema 8/10 non è ancora stato provato in Windows (prova in VM, con UltraUXThemePatcher installato dall'utente).

## Da provare (utente)
1. Installare il setup 1.7.1.2 e controllare che l'app indichi la 1.7.1.2.
2. Le prove della 1.7.1.1 ancora aperte (Cestino pieno, Aero Lite acceso e spento): vedi `Docs\CHANGELOG-1.7.1.1.md`.
3. Facoltativo: la prova del tema 8/10 in VM con il pacchetto `Prova-Tema-810` (ricrearlo dalla 1.7.1.2 con `Tools\Theme\Prova\Crea-Pacchetto-Prova.ps1`).
