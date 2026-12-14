# OGD RetroShell 1.7.1.1 PRE-ALPHA - correzioni dal primo Applica su Windows reinstallato (10/12/2026)

Base: 1.7.1.0 PRE-ALPHA. Origine: report dell'utente `OGD-RetroShell-reports.zip` (Applica delle 07:48-07:51 del 10/12, Windows 11 build 26200.9457 appena reinstallato). Versione decisa dall'utente: "Sì, in 1.7.1.1".

## Correzioni
- **Cestino pieno con l'icona del Cestino vuoto.** Applica e Riparazione (all'apertura dell'app e ogni 15 minuti con il guardiano) mettevano sempre l'icona "vuoto" come icona attuale del Cestino. Ma quella voce la cambia Windows stesso quando il Cestino si riempie o si svuota, quindi la riparazione "correggeva" uno stato giusto e un Cestino pieno sembrava vuoto. Nel report del 10/12 il Cestino era pieno (`imageres.dll,-54`) ed è stato "riparato" 30 secondi dopo l'Applica. Ora:
  - Applica sceglie l'icona piena o vuota guardando se nel Cestino c'è qualcosa;
  - la Riparazione accetta tutte e due le nostre icone e interviene solo se Windows ha messo un'icona non nostra.
- **Aspetto piatto e Prestazioni in conflitto con Aero Lite.** Tutti e due spengono le trasparenze di Windows (`EnableTransparency = 0`), mentre Aero Lite le riaccende perché servono al vetro. Il controllo segnalava quindi sempre una voce "non applicata" (aspetto piatto non attivo, Prestazioni 1 voce diversa) anche con tutto in ordine. Ora, con Aero Lite attivo, i due moduli considerano giuste le trasparenze accese.
- **Togliere la spunta di Aero Lite ora lo toglie davvero.** Prima solo "Rimuovi tutto" lo rimuoveva. Ora, se Aero Lite è attivo e in Applica la spunta è tolta, viene rimosso per primo, con i valori originali salvati, e poi si applica il resto.
- **Numero di versione corretto ovunque.** Molti moduli scrivevano ancora "1.7.0.0" nei report e nel nome del punto di ripristino.

## Aero Lite: il vetro ora si vede (DLL 1.7.1.1)
Segnalazione dell'utente (10/12): "la trasparenza stile 7 non funziona affatto, anche con la dll installata". La DLL era caricata e il registro diceva "taskbar glass applied", ma:
- **Barra delle applicazioni.** In Windows 11 il contenuto della barra è un'isola XAML (`Windows.UI.Composition.DesktopWindowContentBridge`) che dipinge un proprio sfondo pieno sopra la finestra: il vetro c'era ma restava coperto. Ora la DLL usa l'interfaccia documentata di diagnostica XAML di Windows (`xamlom.h`: `InitializeXamlDiagnosticsEx`, `IVisualTreeService`, `IXamlDiagnostics`) solo dentro Esplora risorse. Trova il rettangolo `BackgroundFill` dello sfondo della barra (anche sui monitor secondari) e lo rende invisibile (opacità 0), così sotto si vede il vetro. Niente viene modificato in memoria o su disco: riavviando Esplora risorse senza Aero Lite torna la barra normale. Nuovo file `Shell\src\aero_xaml.cpp`.
- **Finestre di Esplora file.** La "barra del titolo d'accento" colorava il titolo in tinta piena e copriva il vetro. Con Aero Lite attivo ora viene saltata; il bordo d'accento resta, se scelto.
- **Esportazioni della DLL.** Due funzioni COM in più, `DllGetClassObject` e `DllCanUnloadNow`, che rispondono solo al nostro CLSID. I controlli (`Update-ShellManifest.ps1`, `Tools\CI\Test-DllExports.ps1`) ammettono esattamente queste due, oltre alle 20 di `System32\dxgi.dll`.

### Limiti (onesti)
- La zona dei file di Esplora file resta opaca: la dipinge Esplora file stesso. Il vetro si vede nel titolo, nell'intestazione e nei bordi.
- Il nome `BackgroundFill` è quello della barra di Windows 11 25H2: un aggiornamento di Windows può cambiarlo, e in quel caso la barra torna semplicemente normale.
- Effetto a schermo non verificato da Claude: la prova la fa l'utente. Nel registro `%LOCALAPPDATA%\OGD\RetroShell\Shell\ogdshell.log` devono comparire "XAML diagnostics started", "XAML visual tree followed" e "taskbar XAML background hidden".

## Tema sperimentale "OGD Retro 8/10": strumento (13/12)
- `Tools\Theme\OgdStyleTool` ha il nuovo comando `catalogo` (`Catalog.cs`): elenca classi, parti, stati e proprietà di uno stile `.msstyles` con le immagini usate e crea un'anteprima HTML. Serve a scegliere cosa ridisegnare. Non fa parte dell'app e non cambia niente in Windows. Dettagli in `Docs\PROGETTO-TEMA-PIATTO-SPERIMENTALE.md`.
- Pacchetto di prova per VM o Windows Sandbox (fase 4): `Tools\Theme\Prova\` (`Crea-Pacchetto-Prova.ps1`, `Prova-Tema-810.ps1`, menu `PROVA-TEMA-810.cmd`) e comando `ricetta-numerica`, per ricostruire lo stile nella VM senza il Windows SDK. Il pacchetto si crea fuori dalla cartella del progetto e non va negli zip. Sul PC non viene applicato niente.
- Nuovo comando `ricetta` (`Recipe.cs`) e prima ricetta `Tools\Theme\Ricette\OGD-Retro-810.json` (gruppo 1: pulsanti piatti con bordo, caselle e radio ridisegnate, in chiaro e in scuro). Lo stile che ne esce si costruisce sul PC a partire da quello di Windows e non si distribuisce. Non ancora provato in Windows.

## Invariato
- **Smart App Control.** Dopo la reinstallazione era tornato su "Valutazione" e la DLL non firmata veniva bloccata. L'utente lo ha spento il 10/12.

## File modificati
`Shell\src\aero_xaml.cpp` (nuovo), `aero_lite.cpp`, `flat_windows.cpp`, `common.h`, `dxgi.def`, `dllmain.cpp`, `version.rc`, `Shell\CMakeLists.txt`, `Shell\Update-ShellManifest.ps1`, `Tools\CI\Test-DllExports.ps1`, `Patch\Win10Icons.ps1`, `Patch\FlatLook.ps1`, `Patch\Performance-Patch.ps1`, `Engine\OGD.RetroShell.Engine\PatchEngine.cs`, numeri di versione (`VERSIONE`, moduli `Patch\*.ps1`, `New-RestorePoint.ps1`, `RIAVVIA-ESPLORA-RISORSE.cmd`, progetto ed entrata del motore), `INDICE.md`.

## Da provare (utente)
1. Ricompilare con `COMPILA-TUTTO.cmd` e installare il setup 1.7.1.1.
2. Con il Cestino pieno: aprire l'app e premere Controlla. Il Cestino deve restare "pieno" e nel registro `riparazioni.log` non deve comparire "Cestino (attuale)".
3. Con Aero Lite attivo: nella Home l'aspetto piatto deve risultare attivo e Prestazioni senza differenze.
4. Con Aero Lite (e Livello DLL) applicato: barra di vetro con la tinta scelta, titolo delle finestre di Esplora file di vetro. Poi togliere la spunta di Aero Lite e premere Applica: la barra deve tornare senza trasparenza.
