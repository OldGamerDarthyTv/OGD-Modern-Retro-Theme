# OGD Modern Retro Theme 2.0.0.8 ALPHA (per il pubblico: 1.0.0.8 BETA) - 22/12/2026

Questo file era `CHANGELOG-2.0.0.0.md`, poi `CHANGELOG-2.0.0.5.md`: la serie 2.0.0 continua qui. Le voci in basso partono dalla 2.0.0.0 ALPHA del 17/12/2026.

Versione decisa da Luis il 17/12/2026: l'app è cambiata quasi tutta, quindi si passa a **2.0.0.0 ALPHA**. Per il pubblico questa sarà la **1.0.0.0 BETA**.
Comprende tutto il lavoro nato come 1.7.3.0 ALPHA DEV, descritto in `Docs\CHANGELOG-1.7.3.0.md`.

## 2.0.0.8 ALPHA (per il pubblico 1.0.0.8 BETA) - 22/12/2026
Numero deciso da Luis il 22/12/2026 ("questa è la 2.0.0.8"). Durante lo sviluppo si chiamava 2.0.0.5 ALPHA HF1. I mod Windhawk OGD passano a `1.0.0.8-beta`.
- **L'app cambia nome: da OGD RetroShell a OGD Modern Retro Theme** (deciso da Luis il 22/12/2026). Motivi: è cambiata quasi tutta, e lo sviluppo si è spostato dalla DLL a Windhawk.
  - Cambiano: nome dell'app, del setup, dei collegamenti nel menu Start e del progetto su GitHub.
  - Restano col vecchio nome, apposta: cartella del programma, cartelle dei dati, chiavi di registro, attività pianificate e DLL. Così il nuovo setup aggiorna l'app già installata, e impostazioni, sfondo in uso e "Rimuovi tutto" continuano a funzionare.
  - Il setup toglie i collegamenti col vecchio nome.
- **Il mod Windhawk si chiama ora OGD Modern Retro Theme** (prima *OGD Completo*; l'identificativo resta `ogd-completo`, così aggiornamenti e impostazioni restano). La sua pagina in Windhawk spiega per bene tutte le parti, le impostazioni, cosa serve e cosa spegnere prima. Nell'app l'opzione ha un nome più chiaro.
- **Ripristino completo quando si disinstalla (corretto).** Il programma di disinstallazione è a 32 bit e avviava un PowerShell a 32 bit, che vede un altro registro: restavano le icone OGD e il mod in Windhawk, e la vecchia DLL dava errore. Ora il ripristino gira sempre a 64 bit, controlla che ogni originale sia tornato, archivia il backup solo se è riuscito e avvisa se qualcosa non torna. La domanda sul Retro Debloater ora propone Sì.
- **Recupero dei ripristini rimasti a metà**: al prossimo Applica o Ripristino gli originali delle icone si riprendono dai backup archiviati, anche se una versione precedente aveva salvato le icone OGD come originali.
- **Requisiti nel setup**: oltre a .NET 11, installa da winget PowerShell 7 e Windhawk quando mancano. Le voci sono già spuntate; chi non li vuole può togliere la spunta. La disinstallazione li lascia sul PC.
- **Controllo del PC all'avvio (corretto).** L'app restava in attesa del guardiano dei limiti di PowerShell e il primo controllo non partiva mai: DLL, stato e opzioni si sbloccavano solo dopo un Applica. Ora il controllo parte da solo appena l'app si apre.
- **DLL facoltativa**: resta nell'app per alleggerire Esplora file (niente Mica, finestre istantanee). I temi li applica il mod Windhawk, e la DLL lascia al tema la forma degli angoli.
- **Riquadro dei temi**: anteprime sempre in 16:9 e pagina con larghezza massima, adatte a finestre strette, 16:9, 21:9 e 32:9.
- **OGD Start rifatto**: ogni tema ha la struttura del suo Windows. 10: barra laterale, elenco dalla A alla Z con salto per lettera, riquadri a gruppi. 8: schermo intero con riquadri colorati e pagina di tutte le app. 7: colonna bianca, luoghi su vetro, "Tutti i programmi" e ricerca in basso. XP: fascia blu con l'utente, due colonne, freccia verde, "Disconnetti" e "Spegni computer". Tasto destro: "Aggiungi a Start".
- **OGD Start si chiude sempre**: al primo clic fuori, con il tasto Windows, con Esc e con un secondo clic su Start (prima poteva riaprirsi o restare bloccato).
- **Ricerca di OGD Start rifatta**: tutte le app di Windows e i collegamenti sul desktop, parole in qualsiasi ordine, senza accenti, iniziali, nomi inglesi, un errore di battitura; anche impostazioni e documenti, pure con l'indice di Windows spento.
- **Quattro temi: Windows 10, 8, 7 e XP**, tutti selezionabili nella pagina Patch. Cambiano barra, pulsante Start, finestre di Esplora file e OGD Start (riquadri per 10 e 8, due colonne per 7 e XP). Icone, sfondo, menu e il resto si scelgono a parte.
- **Icone e sfondi per i temi**: Metro (viola) per Windows 8, Aurora (verde acqua) per Windows 7, Orizzonte per Windows XP; Prisma (blu) a scelta. Windows 10 tiene il set originale. Ogni set ha 55 icone proprie, le altre restano quelle moderne; due sfondi 4K per set, chiaro e scuro.
- **Cambio rapido del tema**: dall'app ("Passa subito a questo tema") o da OGD Start (pennello in basso), al volo e senza ricompilare.
- **Compatibile con Windhawk 2.0**, che arriva senza compilatore: in quel caso l'app installa la copia già compilata del mod. Con la 1.7.3 compila come prima.
- Nuova parte del mod **Menu ed Esplora file**: finestre, dialoghi e menu piatti, menu contestuale classico e barra multifunzione, come faceva la DLL ma senza file dentro Windows.
- App: voce **Togli la vecchia DLL** (riquadro Livello DLL, spenta di partenza): toglie `C:\Windows\dxgi.dll` solo se l'utente la spunta.
- **Il setup toglie prima le versioni precedenti.** A ogni installazione cancella programma, script e risorse di qualunque versione più vecchia dell'app, poi copia i nuovi. Restano sfondi, temi, report e tutte le modifiche fatte a Windows.
- **Disco di sistema (C:) con la barra.** L'icona del disco di sistema era impostata per tutto il PC e questa scelta di Windows vince su quella per utente: le barre dei dischi non potevano disegnarla, così C: appariva più grande e senza barra. Ora l'icona del disco di sistema è impostata per utente; una impostazione per tutto il PC messa da una versione precedente viene tolta e rimessa com'era.
- **Spazio scritto nella barra.** Nelle icone grandi (da 64 pixel in su) la barra è un po' più alta e dentro c'è lo spazio **libero / totale**, per esempio 221/462 GB o 216 GB/3,6 TB. L'icona si aggiorna anche quando cambia il numero dei GB, non solo la percentuale.
- **Barra a semaforo, come il quadrante dei dischi:** verde sotto il 30% usato, blu fino al 50%, giallo fino al 65%, giallo scuro fino all'80%, arancio-rosso fino al 90%, rosso quando resta meno del 10% libero. Nella barra la cifra esatta con un decimale (`220,4/461,8 GB`); dove non c'è posto, senza decimali.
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

## Aggiunto il 17-18/12 (prima della pubblicazione come 1.0.0.0 BETA)
- **OGD Stile**, motore di stile #OGD scritto da zero e incluso in OGD Completo: ridisegna la barra di Windows 11 in stile Windows 10 senza altri mod.
  - Colori OGD per fondo e bordo della barra (varianti scuro, chiaro, nero e oro).
  - Pulsanti squadrati e a tutta altezza; lineetta delle app aperte piatta e larga; menu e suggerimenti squadrati.
  - Quando il mod si spegne, rimette ogni valore com'era.
- **Pulsante Start → OGD Start**: il clic sinistro apre direttamente OGD Start, senza passare dallo Start di Windows. Il clic destro (Win+X) resta di Windows.
- **Interruttore in OGD Start** (in fondo alla finestra) per scegliere quale Start aprire con il tasto Win e il pulsante Start. Maiusc+clic sul pulsante apre l'altro, una volta.
- **OGD Volume**: icona del volume a quadrante con i colori dei dischi; rotellina per alzare e abbassare, clic per il mixer, clic destro per il muto.
- **Immagini recenti** in Impostazioni > Sfondo: il tema mette 5 sfondi OGD; "Rimuovi tutto" rimette la lista di prima.
- I mod **Taskbar Styler e Start Menu Styler non servono più**: il tema OGD spegne Taskbar Styler se c'è, per evitare conflitti.
- Correzioni: crash di Esplora risorse alla ricompilazione del mod; il ripristino non ricrea più mod disinstallati dall'utente.
- La pagina dei mod in Windhawk spiega che il tema completo richiede l'app installata con il setup.
- **Logo #OGD sul pulsante Start** al posto di quello di Windows (che è un marchio Microsoft e non viene ridisegnato). Il tema copia il logo in `%LOCALAPPDATA%\OGD\RetroShell\Stile`; senza l'app installata il pulsante tiene il suo logo.

## 2.0.0.5 ALPHA (per il pubblico 1.0.0.5 BETA) - 22/12/2026
Numero deciso da Luis il 22/12/2026 ("aumentiamo di versione alla 2.0.0.5"): raccoglie HF1 e HF2 qui sotto, senza altre modifiche. I mod Windhawk OGD passano a `1.0.0.5-beta`, come la versione pubblica.
- **Correzione:** quando l'app installa OGD Completo scrive anche le impostazioni di partenza del mod, come l'editor di Windhawk. Prima mancavano e le parti risultavano spente (orologio, volume, quadrante dei dischi); quelle già cambiate dall'utente restano com'erano.

## HF2 - 22/12/2026 (2.0.0.0 ALPHA HF2, per il pubblico 1.0.0.0 BETA HF2)
- **Windhawk non si installa più da solo.** Sotto la voce Windhawk c'è l'opzione **"Installa Windhawk"**, spenta di default e mai spuntata dall'app (nemmeno dal pulsante "Tema OGD Windows 10"). Solo con quella spunta l'app installa Windhawk con winget. Senza, se Windhawk manca, la parte Windhawk viene saltata e l'app spiega cosa fare.
- Se Windhawk è installato, la voce Windhawk installa e accende OGD Completo come in HF1.
## HF1 - 22/12/2026 (2.0.0.0 ALPHA HF1, per il pubblico 1.0.0.0 BETA HF1)
- **Windhawk installato dall'app.** Con la voce "Tema OGD Windows 10 con Windhawk" spuntata, Applica controlla se Windhawk c'è e funziona. Se manca lo installa con winget (pacchetto ufficiale RamenSoftware.Windhawk); se non gira lo avvia.
- **OGD Completo installato e acceso dall'app.** Non serve più incollarlo nell'editor: l'app lo compila con il compilatore di Windhawk e lo registra come mod locale. Se c'è già la stessa versione non lo ricompila. Se è installato dal catalogo di Windhawk usa quello.
- **Ripristino:** togliendo la spunta, il mod viene tolto se l'aveva messo l'app (o rimesso com'era se c'era già). Windhawk resta installato.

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
2. In Windhawk: crea un mod nuovo, incolla OGD Completo (`Windhawk\ogd-completo.wh.cpp`) e compilalo. Non servono altri mod.
3. Nell'app:
   - premi "Tema OGD Windows 10", poi Applica, poi controlla i report sul Desktop;
   - premi "Rimuovi tutto": tutto deve tornare come prima.

