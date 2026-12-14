# Tema piatto sperimentale "OGD Retro 8/10": progetto (10/12/2026)

Stato (13/12/2026): **aspetto e nome approvati; fatte la fase 1 (lettura e scrittura) e la fase 2 (catalogo) dello strumento; fase 3 avviata con il gruppo 1 (pulsanti, caselle, radio); fase 4 pronta: pacchetto di prova per VM o Windows Sandbox.** Non è ancora stato provato in Windows: la prova la fa l'utente in VM, con UltraUXThemePatcher.

## Richieste dell'utente (10/12/2026)
- "ridisegniamo il tema piatto, una via di mezzo tra 10 ed 8, mettiamolo come sperimentale per chi vuole provarlo"
- "deve come sempre avere l'obbiettivo di essere bello ma più leggero (molto più leggero) del tema di 11"
- "windows 11 applica troppo 3d a windows in generale nelle finestre e nei temi, dobbiamo migliorare quel punto li creando dei files nuovi che alleggeriscano togliendo un pò di 3d e lasciando comunque il tema bello da vedere"
- "cerca anche gli sdk che ha pubblicato microsoft in modo da studiare bene tutte le prossime modifiche"

## Cosa sappiamo già (verificato)
- **Lo stile di Windows 10 non si può usare così com'è:** su 26300 rompe Esplora file sia in chiaro sia in scuro (prove del 2026, nota canonica). La base deve quindi essere lo **stile di Windows 11** (`C:\Windows\Resources\Themes\aero\aero.msstyles`, 1,86 MB).
- **Contenuto dello stile di Windows 11** (letto il 10/12 sul PC, build 26200): **1.611 immagini** (risorse IMAGE) più le tabelle delle proprietà (VARIANT, VMAP, RMAP, AMAP, CMAP, BCMAP, PVL, STREAM, PACKTHEM_VERSION). Ogni parte dei controlli (pulsanti, barre di scorrimento, schede, menu, caselle, barre di avanzamento...) è disegnata con un'immagine PNG con trasparenza, ridimensionata a 9 riquadri.
- **Firma:** Windows carica solo stili firmati da Microsoft. Un nostro file `.msstyles` funziona solo con **UltraUXThemePatcher**, che sul PC dell'utente è installato (4.6.1). Per questo il tema è **sperimentale e facoltativo**: chi non ha UXTP non lo vede e nell'app la voce è spenta.
- **Regola in vigore:** non toccare mai `uxtheme.dll`, `uxinit.dll`, `themeui.dll` e non eseguire `sfc`. Il nostro tema è un **file nuovo** in una cartella nostra; quelli di Windows non vengono modificati.
- Microsoft documenta come si **usano** gli stili (classi, parti, stati) ma dichiara di **non supportare la creazione** di file `.msstyles` ([Visual Styles Overview](https://learn.microsoft.com/en-us/windows/win32/controls/visual-styles-overview)). Il formato lo studiamo noi: c'è già il lavoro in `OGD_RetroShell_Patch\Lab` (PACKTHEM_VERSION 4, 329 classi comuni tra 10 e 11, firma).

## Perché sarà "molto più leggero" (e non solo più bello)
Il costo grafico di Windows 11 viene da due cose:
1. **Composizione di DWM**: Mica, acrilico, ombre, animazioni, angoli arrotondati con antialiasing. Questa parte la togliamo già con Aspetto piatto, Prestazioni e la DLL (finestre squadrate, senza Mica, apertura istantanea).
2. **Disegno dei controlli**: ogni parte è una PNG con trasparenza che va scalata e fusa (alpha blending) a ogni ridisegno.

Il tema nuovo agisce sul punto 2:
- dove possibile, la parte non usa più un'immagine ma un **riempimento pieno con bordo** (tipo `BorderFill` dello stile): il disegno passa da "scala e fondi una PNG" a "riempi un rettangolo e traccia un bordo", la cosa più economica che uxtheme sappia fare;
- dove serve ancora un'immagine (glifi, frecce, segni di spunta), la sostituiamo con una **senza sfumature né ombre**, a colori pieni e di misura giusta (niente ridimensionamento);
- niente angoli arrotondati disegnati nelle immagini, niente sfumature 3D, niente luci e ombre interne;
- risultato atteso: file molto più piccolo (stima: sotto la metà di 1,86 MB) e meno lavoro a ogni ridisegno. **Da misurare** con `Measure-Responsiveness.ps1` prima e dopo; nessun guadagno va dichiarato senza misure.

## Aspetto: "via di mezzo tra 8 e 10"
| Elemento | Windows 8 | Windows 10 | OGD Retro 8/10 (proposta) |
|---|---|---|---|
| Pulsanti | pieni, grigi, bordo netto | bordo sottile grigio, fondo chiaro | **fondo pieno leggermente colorato (come 8), bordo sottile 1 px (come 10)**, al passaggio del mouse il colore d'accento chiaro |
| Barre di scorrimento | larghe, piene | sottili, grigie | **media larghezza, cursore pieno senza frecce 3D** |
| Schede | piene e colorate | linea sotto la scheda attiva | **scheda attiva piena color accento tenue + linea d'accento di 2 px** |
| Caselle e pulsanti radio | quadrati pieni | quadrati sottili | **quadrati netti, spunta d'accento piena** |
| Barre di avanzamento | piene verdi | sottili d'accento | **piena, colore d'accento, senza animazione "luccicante"** |
| Menu | pieni, nessun bordo | bordo sottile, ombra | **pieni, bordo 1 px, nessuna ombra** |
| Titolo finestre | pieno colorato | bianco o d'accento | **colore d'accento pieno sulla finestra attiva (già nella DLL), grigio chiaro sulle inattive** |
| Angoli | squadrati | squadrati | **squadrati** (DLL) |

Varianti: **chiaro e scuro**, come il resto di RetroShell. Il colore d'accento è quello scelto in Windows.

## Come si costruisce (piano a fasi)
1. **Strumento nostro di lettura/scrittura** `Tools\Theme\OgdStyleTool` (C# .NET 11, codice nostro GPL-3): estrae le 1.611 immagini e le tabelle delle proprietà con le funzioni di Windows per le risorse (`LoadLibraryEx` come file di dati, `EnumResourceNames`; `BeginUpdateResource`/`UpdateResource` per scrivere). Prima prova: **estrarre e rimettere tutto identico** e controllare che il file funzioni uguale (giro a vuoto).
2. **Catalogo delle parti**: elenco classe/parte/stato con anteprima, usando i nomi documentati da Microsoft ([Parts and States](https://learn.microsoft.com/en-us/windows/win32/controls/parts-and-states), [Aero Style Classes, Parts, and States](https://learn.microsoft.com/en-us/windows/win32/controls/aero-style-classes-parts-and-states)).
3. **Ridisegno a gruppi**, dal più visibile: pulsanti, caselle, schede, barre di scorrimento, menu, barre di avanzamento, intestazioni degli elenchi, campi di testo. Ogni gruppo si prova da solo.
4. **Installazione** nel modulo dei temi: file in `%LOCALAPPDATA%\Microsoft\Windows\Themes\OGD RetroShell\Styles\OGDRetro810\`, mai in `C:\Windows`. Nuovi temi "OGD Retro 8/10 chiaro/scuro". Voce nell'app **"Sperimentale: tema OGD Retro 8/10 (serve UltraUXThemePatcher)"**, spenta di base. "Rimuovi tutto" torna allo stile di prima, come fa già oggi con UXTP.
5. **Prove**: in VM prima, poi sul PC dell'utente. Controllare Esplora file in chiaro e scuro (il punto dove lo stile di 10 falliva), Pannello di controllo, dialoghi, Blocco note classico, programmi Win32. Misure prima e dopo.

## Cosa NON cambia (limiti onesti)
- **Start, Impostazioni, centro notifiche, barra delle applicazioni e app moderne sono XAML/WinUI**: non usano gli stili `.msstyles`, quindi questo tema non li tocca. Per la barra c'è già la strada della diagnostica XAML (Aero Lite 1.7.1.1); per Start e Impostazioni servirà un lavoro a parte.
- **Barra del titolo e pulsanti di chiusura** li disegna DWM: in parte dallo stile (classe DWMWINDOW), in parte no. Da verificare nella fase 2.
- Un aggiornamento importante di Windows può cambiare lo stile di sistema: il tema va ricontrollato a ogni aggiornamento (UxTheme-Compat già avvisa).

## SDK e documentazione Microsoft da usare (ricerca del 10/12/2026)
| Cosa | Versione | A cosa serve qui |
|---|---|---|
| **Windows SDK** | installato 10.0.26100; ultimo pubblicato **10.0.28000.3231** (ottobre 2026), serie 26100 fino a **10.0.26100.9457**, la stessa build del PC | header di uxtheme, DWM, XAML diagnostics. Proposta: installare la 26100.9457 (stessa build del PC); la 28000 solo quando Windows passerà a 26H2/28000 |
| **Windows App SDK** | stabile **2.7.2** (8/12/2026) | eventuale futura interfaccia WinUI 3 di RetroShell, materiali Mica/acrilico. Non serve per il tema |
| **DWM** (`dwmapi.h`) | documentato | angoli (`DWMWA_WINDOW_CORNER_PREFERENCE`, da 22000), materiali (`DWMWA_SYSTEMBACKDROP_TYPE`, da 22621), colori di titolo e bordo: già usati dalla DLL |
| **XAML Diagnostics** (`xamlom.h`) | documentato, da Windows 10 1703 | barra delle applicazioni (Aero Lite 1.7.1.1); in futuro Start e Impostazioni |
| **Visual Styles / uxtheme** | documentato per l'uso, non per la creazione di `.msstyles` | catalogo classi/parti/stati del tema 8/10 |
| **Theme File Format** | documentato | file `.theme` dei nuovi temi |

Fonti:
- [Windows SDK downloads](https://learn.microsoft.com/en-us/windows/apps/windows-sdk/downloads)
- [What's new for developers](https://learn.microsoft.com/en-us/windows/apps/whats-new/whats-new-for-developers)
- [Windows App SDK downloads](https://learn.microsoft.com/en-us/windows/apps/windows-app-sdk/downloads)
- [WindowsAppSDK releases](https://github.com/microsoft/windowsappsdk/releases)
- [DWMWINDOWATTRIBUTE](https://learn.microsoft.com/en-us/windows/win32/api/dwmapi/ne-dwmapi-dwmwindowattribute)
- [DWM_SYSTEMBACKDROP_TYPE](https://learn.microsoft.com/en-us/windows/win32/api/dwmapi/ne-dwmapi-dwm_systembackdrop_type)
- [XAML Diagnostics](https://learn.microsoft.com/en-us/windows/win32/api/_xaml_diagnostics/)
- [InitializeXamlDiagnosticsEx](https://learn.microsoft.com/en-us/windows/win32/api/xamlom/nf-xamlom-initializexamldiagnosticsex)
- [Visual Styles Overview](https://learn.microsoft.com/en-us/windows/win32/controls/visual-styles-overview)
- [Visual Styles Reference](https://learn.microsoft.com/en-us/windows/win32/controls/uxctl-ref)
- [Theme File Format](https://learn.microsoft.com/en-us/windows/win32/controls/themesfileformat-overview)

## Decisioni chieste all'utente
1. Approvare l'aspetto (bozza visiva in chat) e il nome "OGD Retro 8/10".
2. Approvare l'installazione del Windows SDK 10.0.26100.9457 (download Microsoft).
3. In che versione mettere il tema sperimentale (es. 1.8.0.0).

## Avanzamento
- **10/12/2026, fase 1 avviata:** `Tools\Theme\OgdStyleTool` (C# .NET 11, GPL-3) con i comandi `info`, `estrai`, `ricostruisci`, `confronta`. Si rifiuta di scrivere dentro `C:\Windows`.
- **Giro a vuoto riuscito** su una copia dello stile di Windows 11 (build 26200): 1.627 risorse estratte e riscritte, **0 mancanti, 0 diverse**. Il file originale non è stato toccato.
  - Al primo tentativo lo strumento leggeva anche il file della lingua italiana (`it-IT\aero.msstyles.mui`) e falliva. Ora legge solo il file dello stile.
- Il file ricostruito non è ancora stato caricato in Windows: serve UXTP e va provato prima in VM.
- **L'utente vuole chiaro e scuro** (confermato il 10/12). Lo stile di Windows 11 ha già le classi scure (`DarkMode_*`): vanno ridisegnate entrambe.
- Prossimo passo: catalogo classe/parte/stato delle 1.611 immagini (fase 2).
- **13/12/2026, fase 2 fatta: comando `catalogo`** (`Tools\Theme\OgdStyleTool\Catalog.cs`).
  - Uso: `OgdStyleTool catalogo <file.msstyles> <cartella> [<cartella um dell'SDK>]`. Scrive `catalogo.json`, `catalogo.csv`, `catalogo.html` (anteprima con le immagini) e `immagini\<id>.png`. **Contengono immagini Microsoft: solo studio locale, mai pubblicarli.**
  - I nomi di proprietà, parti e stati li legge al momento dagli header dell'SDK installato (`vssym32.h`, `vsstyle.h` di Windows SDK 10.0.26100): nel nostro codice non è copiato niente di Microsoft. Senza SDK restano i numeri.
  - **Formato della tabella VARIANT**, verificato sullo stile di Windows 11 build 26300: intestazione di 32 byte (proprietà, tipo, indice della classe, parte, stato, valore breve, riservato, dimensione), poi i dati allineati a 8 byte. Per le immagini (tipo FILENAME, 206) il "valore breve" è il numero della risorsa IMAGE; per i caratteri (FONT, 210) è il numero della stringa nel file `.mui`. Le classi in CMAP sono stringhe separate da zeri, con zeri di riempimento da saltare.
  - **Risultati sullo stile di Windows 11 (26300):**
    - 370 classi, 11.132 proprietà, 2.133 riferimenti a immagini: tutte le 1.611 immagini sono usate (993 KB su 1,86 MB del file);
    - 1.874 riferimenti su 2.133 hanno il nome della parte dall'SDK; gli altri sono parti non documentate (restano numeriche);
    - BGTYPE: 941 parti disegnate con immagini (BT_IMAGEFILE), solo 79 già con riempimento e bordo (BT_BORDERFILL), 26 senza sfondo. Il grosso del lavoro della fase 3 è passare le parti scelte da BT_IMAGEFILE a BT_BORDERFILL;
    - ogni parte ha l'immagine in 8 misure (IMAGEFILE a 96 dpi e da IMAGEFILE1 a IMAGEFILE7 per gli altri DPI) e gli stati sono sovrapposti nella stessa immagine (per esempio il pulsante: 13×66, 6 stati, margini 6,6,5,5);
    - 69 classi scure (`DarkMode_*` e simili) usano immagini;
    - classi con più byte di immagini: Button 178 KB, Navigation 78 KB, ListView 71 KB, ScrollBar 70 KB, Tooltip 68 KB, Window 56 KB.
  - **Verifiche:** compilato con 0 errori e 0 avvisi (SDK .NET 11.0.101). Il catalogo C# coincide riga per riga con un prototipo Python indipendente (2.133 righe, 0 differenze). Il giro a vuoto della fase 1 dà ancora 1.627 risorse identiche. La scrittura in `C:\Windows` viene rifiutata.
  - Prossimo passo (fase 3): scegliere il primo gruppo da ridisegnare (proposta: pulsanti, caselle e pulsanti radio, in chiaro e in scuro) e aggiungere allo strumento la scrittura delle proprietà (cambiare BGTYPE, colori e bordi nella tabella VARIANT).
- **13/12/2026, fase 3, gruppo 1 costruito (pulsanti, caselle, pulsanti radio; chiaro e scuro).** Scelta dell'utente: "Sì, fase 3".
  - **Come funziona:** nuovo comando `OgdStyleTool ricetta <aero.msstyles> <ricetta.json> <uscita.msstyles> [--accento auto|#RRGGBB]` (`Recipe.cs`). La ricetta è un file nostro (`Tools\Theme\Ricette\OGD-Retro-810.json`, GPL) e viene applicata allo stile di Windows **presente sul PC**. Il file che esce contiene risorse Microsoft: si costruisce in locale e non si pubblica mai. Il colore d'accento viene letto da Windows (`HKCU\Software\Microsoft\Windows\DWM\AccentColor`), oppure lo si passa con `--accento`.
  - Una ricetta può impostare o togliere proprietà per classe, parte e stato (con i nomi dell'SDK), e sostituire le immagini di una parte con immagini piatte disegnate dallo strumento: stesse misure, stesse 7 varianti DPI, stesso ordine degli stati. Le immagini che non servono più vengono tolte dal file. Lo strumento si ferma se un'immagine è condivisa con parti che la ricetta non tocca.
  - **Pulsanti** (`Button`, `Explorer::Button`, `DarkMode_Explorer::Button`, `DarkMode_DarkTheme::Button`): BT_IMAGEFILE → **BT_BORDERFILL**, bordo di 1 px, opachi (TRANSPARENT falso), colori per Normale, Sopra, Premuto, Spento e Predefinito; tolte le 3 immagini (#526, #552, #560).
  - **Caselle** (20 stati) **e radio** (8 stati): 42 immagini ridisegnate, piatte, senza sfumature né ombre. Casella: quadrato netto, piena di accento con la spunta quando è selezionata. Radio: anello e punto d'accento. Le caselle sono opache (TRANSPARENT falso).
  - **Verifiche (13/12, sulla copia dello stile di 26300 con accento #D0000C):**
    - compilazione con 0 errori e 0 avvisi;
    - `confronta`: diverse solo VARIANT e le 42 immagini, mancano solo le 3 tolte;
    - il catalogo rilegge il file nuovo senza errori: le 10.823 proprietà fuori dal gruppo sono identiche e nello stesso ordine; BT_BORDERFILL passa da 79 a 83;
    - anteprima delle immagini e dei colori controllata a schermo;
    - file da 1.863.824 a 1.798.144 byte (-64 KB con il solo gruppo 1).
  - **Non verificato:** se Windows carica e disegna bene il file. Serve UltraUXThemePatcher e una prova, **prima in VM**. Per la prova servono anche il file `.mui` della lingua accanto allo stile e un file `.theme` che lo usi (fase 4).
  - Prossimo passo: fase 4 (installazione di prova in una cartella nostra e tema `.theme`) per provare il gruppo 1 in VM, oppure il gruppo 2 (barre di scorrimento, schede, menu).
- **13/12/2026, fase 4: pacchetto di prova in VM (fatto, prova in Windows ancora da fare).**
  - Nuovi file in `Tools\Theme\Prova\`:
    - `Crea-Pacchetto-Prova.ps1` (sul PC): pubblica lo strumento come exe unico che non ha bisogno di .NET, crea la ricetta numerica, costruisce lo stile e scrive manifest, file `.wsb` e LEGGIMI. Si rifiuta di scrivere dentro la cartella del progetto e in `C:\Windows`;
    - `Prova-Tema-810.ps1` (nella VM): Controlla, Installa, Applica chiaro o scuro, Torna indietro, Togli i file. Usa lo stile già costruito solo se `aero.msstyles` della VM è identico (stesso SHA256), altrimenti lo ricostruisce lì con lo strumento. Installa in `C:\Windows\Resources\Themes\OGD-Retro810\` con UAC, insieme al `.mui` della lingua, e controlla i permessi per le app. Non applica niente senza UltraUXThemePatcher. Salva il tema attuale, controlla dwm ed explorer e apre una cartella; se qualcosa va storto ripristina da solo. Poi fotografa "Opzioni Esplora file" e una finestra di prova con pulsanti, caselle e radio. Registro, JSON e foto finiscono in `Risultati`;
    - `PROVA-TEMA-810.cmd`: menu numerato da [1] a [5], [0] per uscire.
  - Nuovo comando `OgdStyleTool ricetta-numerica`: traduce i nomi della ricetta (parti, stati, proprietà, valori) in numeri, così nella VM non serve il Windows SDK. Per le prove, la variabile `OGDSTYLETOOL_SENZA_SDK=1` fa comportare lo strumento come su un PC senza SDK.
  - Pacchetto costruito in `OGD RetroShell 1.7.1.1 PRE-ALPHA - 2026-12-10\Prova-Tema-810\`, **fuori dalla cartella del progetto**: contiene uno stile ricavato da file Microsoft, quindi non va negli zip né pubblicato.
  - **Verificato sul PC, senza applicare niente a Windows:**
    - compilazione con 0 errori e 0 avvisi; sintassi degli script corretta in PowerShell 5.1 e 7; script solo in ASCII;
    - la ricetta numerica e quella con i nomi danno lo stesso file, byte per byte;
    - senza SDK la ricetta numerica dà lo stesso file, mentre quella con i nomi viene rifiutata con un messaggio chiaro;
    - Controlla dal menu numerato: build 26300.10251, UXTP non installato, stile di base uguale a quello del pacchetto, lingua it-IT;
    - Applica senza UXTP si rifiuta e non cambia niente (tema invariato, nessuna cartella in Windows, nessuno stato salvato);
    - le foto di "Opzioni Esplora file" (con PrintWindow e coordinate DPI corrette) e della finestra di prova vengono bene con il tema attuale.
  - **Limite:** la finestra di prova usa i controlli classici, che restano chiari anche nel tema scuro. Con le API documentate un programma di prova non riesce a fargli usare le classi scure: gli unici tentativi possibili usavano classi solo in parte scure e davano risultati misti. Per lo scuro fa fede "Opzioni Esplora file", che Windows disegna da sé.
  - **Da verificare (utente):** in Windows Sandbox o in una VM, installare UltraUXThemePatcher, riavviare e usare il menu. Nella Sandbox **non è sicuro** che il riavvio richiesto da UXTP mantenga lo stato: se si perde, serve una VM vera (Hyper-V o VirtualBox, oggi non installati).
  - Backup: `Backup-prima-Prova-VM-20261213-055930` nella cartella della 1.7.1.1. Ripristino: ricopiare i file dello strumento e cancellare `Tools\Theme\Prova\` e la cartella `Prova-Tema-810`.
