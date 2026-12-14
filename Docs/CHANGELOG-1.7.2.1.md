# OGD RetroShell 1.7.2.1 PRE-ALPHA - unione della 1.7.2.0 (GitHub) con la 1.7.1.1 e la 1.7.1.2 (locali) (14/12/2026)

Versione decisa dall'utente il 14/12/2026. Dopo la 1.7.1.0 il lavoro si era diviso in due rami:
- **1.7.2.0** (09/12, su GitHub): menu di OGD Start nello stile del menu, con Blocca, Disconnetti e Iberna;
- **1.7.1.1 e 1.7.1.2** (10-13/12, sul PC dell'utente): correzioni di Cestino e Aero Lite, vetro della barra, strumenti del tema sperimentale "OGD Retro 8/10".

La 1.7.2.1 li riunisce: contiene tutto il lavoro di entrambi i rami. L'unione l'ha fatta git; l'unico conflitto era il numero in `VERSIONE`.

## Cosa contiene
- Dalla 1.7.2.0: menu di spegnimento, utente e app di OGD Start con lo stesso aspetto del menu (OGD Start 1.5.1.0). Vedi `Docs\CHANGELOG-1.7.2.0.md`.
- Dalla 1.7.1.1: Cestino pieno visto di nuovo come pieno; Aero Lite (vetro della barra con `Shell\src\aero_xaml.cpp`, trasparenze tenute accese, Aero Lite tolto quando si toglie la spunta); numeri di versione corretti. Vedi `Docs\CHANGELOG-1.7.1.1.md`.
- Dalla 1.7.1.2: strumenti del tema sperimentale in `Tools\Theme`, che non fanno parte dell'app installata. Vedi `Docs\CHANGELOG-1.7.1.2.md` e `Docs\PROGETTO-TEMA-PIATTO-SPERIMENTALE.md`.

## Altre correzioni
- `Patch\RIAVVIA-ESPLORA-RISORSE.cmd` e `Tools\Theme\Prova\PROVA-TEMA-810.cmd` tornano a fine riga Windows (CRLF). Nella 1.7.1.1 e nella 1.7.1.2 avevano fine riga Unix, che nei file batch può far funzionare male i salti (`goto`) dei menu.
- Tolto dal repository un file compilato di Python finito lì per errore (`Tools\__pycache__`).

## Numeri di versione
`VERSIONE`, motore, DLL (`CMakeLists.txt`, `version.rc`, `dllmain.cpp`, `Update-ShellManifest.ps1`, `shell-manifest.json`), moduli `Patch\*.ps1`, `New-RestorePoint.ps1`, `RIAVVIA-ESPLORA-RISORSE.cmd`, `OgdStyleTool.csproj`, `Prova-Tema-810.ps1`. L'interfaccia Electron resta a 1.7.2, perché usa tre numeri.

## Da provare (utente)
1. Installare il setup 1.7.2.1 e controllare che l'app indichi la 1.7.2.1.
2. OGD Start (riapplicare "Extra - OGD Start e Impostazioni OGD"): pulsante di spegnimento, pulsante utente, clic destro su un'app.
3. Le prove della 1.7.1.1 ancora aperte: Cestino pieno, Aero Lite acceso e spento, vetro della barra.
