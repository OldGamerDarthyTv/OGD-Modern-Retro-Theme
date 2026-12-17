# OGD RetroShell 2.0.0.0 ALPHA (per il pubblico: 1.0.0.0 BETA) - 17/12/2026

Versione decisa da Luis il 17/12/2026: l'app è cambiata quasi tutta, quindi si passa a **2.0.0.0 ALPHA**. Per il pubblico questa sarà la **1.0.0.0 BETA**.
Comprende tutto il lavoro nato come 1.7.3.0 ALPHA DEV, descritto in `Docs\CHANGELOG-1.7.3.0.md`.

## Cosa c'è
- **Via Aero Lite**, numeri presi dal file `VERSIONE`, **pacchetto sfondi 4K (60)**: vedi `Docs\CHANGELOG-1.7.3.0.md`.
- **Barre dello spazio sulle icone dei dischi**, a ogni grandezza delle icone. Sono rosse sotto il 10% di spazio libero.
- **Pacchetto mod OGD per Windhawk** (cartella `Windhawk\`, dettagli in `Windhawk\README.md`):
  - OGD Finestre;
  - OGD Dischi;
  - OGD Desktop;
  - OGD Barra;
  - il mod unico **OGD Completo**, generato da `Tools\Windhawk\Unisci-Mod.py`;
  - il tema OGD Piatto per Esplora file.
- **Tema OGD Windows 10** (progetto in `Docs\PROGETTO-TEMA-WIN10-WINDHAWK.md`):
  - nella pagina Patch c'è il pulsante "Tema OGD Windows 10", che seleziona tema piatto, tema e sfondo OGD, icone OGD, menu classico, barre dei dischi e Windhawk;
  - la nuova voce Windhawk (`Patch\WindhawkTheme.ps1`) accende OGD Completo, mette lo Start in stile Windows 10, applica la barra e l'Esplora file OGD, porta la barra a sinistra e spegne i mod in conflitto;
  - salva i valori di prima e li rimette identici quando togli la spunta o premi "Rimuovi tutto";
  - Windhawk e i mod li installa l'utente: l'app non li scarica mai.

## Numeri di versione
Sono stati aggiornati:
- `VERSIONE`;
- il motore e `OgdStyleTool`;
- la DLL (`CMakeLists.txt`, `version.rc`, `dllmain.cpp`, `Update-ShellManifest.ps1`, `shell-manifest.json`);
- i moduli `Patch\*.ps1` e `RIAVVIA-ESPLORA-RISORSE.cmd`;
- l'interfaccia (2.0.0) e la schermata iniziale;
- LEGGIMI e README;
- il setup.

OGD Start resta 1.5.1.0, perché è un componente con un numero suo.

## Da provare (utente)
1. Installa il setup 2.0.0.0. L'app e la schermata iniziale devono indicare "2.0.0.0 ALPHA".
2. In Windhawk:
   - compila OGD Completo;
   - installa Windows 11 Start Menu Styler e Windows 11 Taskbar Styler.
3. Nell'app:
   - premi "Tema OGD Windows 10", poi Applica, poi controlla i report sul Desktop;
   - premi "Rimuovi tutto": tutto deve tornare come prima.
