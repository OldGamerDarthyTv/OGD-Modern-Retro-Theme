// ==WindhawkMod==
// @id              ogd-completo
// @name            OGD Modern Retro Theme
// @description     Il tema #OGD per Windows 11 in un mod solo: quattro temi (Windows 10, 8, 7 e XP) per barra, Start e finestre, menu classico, orologio sul desktop, dischi e volume #OGD
// @version         2.0.1.5-dev
// @author          #OGD Productions
// @github          https://github.com/OldGamerDarthyTv
// @homepage        https://github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme
// @include         dwm.exe
// @include         explorer.exe
// @architecture    x86-64
// @compilerOptions -lgdi32 -luser32 -lshell32 -lgdiplus -ladvapi32 -lole32 -loleaut32 -lruntimeobject -ldwmapi -luuid
// @license         GPL-3.0-or-later
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# OGD Modern Retro Theme

Il tema **#OGD** per Windows 11, tutto in **un solo mod**: riporta l'aspetto
di **Windows 10, 8, 7 o XP** (barra, pulsante Start, finestre), a scelta, e ci
aggiunge gli strumenti #OGD (orologio sul desktop con CPU e RAM, quadrante dei
dischi, volume a quadrante). Fa anche quello per cui prima serviva la DLL di
OGD RetroShell: menu e finestre di Esplora file piatti, menu contestuale
classico e barra multifunzione, **senza mettere file dentro Windows**. È il mod dell'app
**OGD Modern Retro Theme** di #OGD Productions, che prima si chiamava **OGD RetroShell**: ha
cambiato nome perché è cambiata quasi tutta e perché lo sviluppo si è spostato
dalla DLL a Windhawk.

Non servono altri mod: tutti gli stili sono scritti da #OGD Productions dentro
questo file. Ogni parte si accende e si spegne da sola, con il suo interruttore
**Attiva questa parte** nelle *Impostazioni* del mod. Cambiare un'impostazione
ricarica il mod: l'effetto è immediato, e spegnendo una parte (o tutto il mod)
ogni cosa torna com'era.

## Le otto parti in breve

| Parte | Dove lavora | Cosa fa |
|---|---|---|
| Finestre | dwm.exe | Angoli squadrati e bordo oro #OGD (o grigio, invisibile, colore tuo) |
| Proprietà dei dischi | explorer.exe | Quadrante #OGD a tacche con la percentuale, colori a semaforo |
| Barra | explorer.exe, solo il processo della barra | CPU, RAM e spazio dei dischi sulla barra (spenta di partenza) |
| Orologio sul desktop | explorer.exe, solo il processo della barra | Ora, data in italiano, CPU, RAM e spazio dei dischi |
| Volume | explorer.exe, solo il processo della barra | Icona del volume a quadrante: rotellina, clic = mixer, clic destro = muto |
| Stile | explorer.exe, solo il processo della barra | Barra e pulsante Start nel tema scelto, logo #OGD, Start che apre OGD Start |
| Menu ed Esplora file | explorer.exe | Finestre, dialoghi e menu piatti; menu contestuale classico; barra multifunzione |
| Spazio nelle cartelle | explorer.exe | In basso a destra in ogni finestra: spazio libero del disco che stai guardando, con barretta colorata |

Il mod entra **solo** in `dwm.exe` (per le finestre) e in `explorer.exe`:
nessun altro programma e nessun gioco viene toccato.

## I quattro temi
La voce **Tema**, in cima alle impostazioni, vale per la barra e per le finestre
di Esplora risorse. Di partenza segue la scelta fatta nell'app o in OGD Start e
**cambia al volo**, senza ricompilare e senza riavviare niente.

| Tema | Barra | Finestre di explorer.exe |
|---|---|---|
| Windows 10 | piatta: scura, chiara oppure nera e oro #OGD | squadrate, titolo nel colore principale |
| Windows 8 | verde acqua a tinta unita | squadrate, bordo e titolo verde acqua |
| Windows 7 | sfumatura blu a effetto vetro, Start rotondo | arrotondate, titolo celeste |
| Windows XP | blu, Start verde, zona dell'orologio celeste | arrotondate, titolo blu |

I disegni sono originali #OGD, ispirati all'epoca. Limiti: il titolo ha una tinta
unita (non un vero vetro) e i pulsanti delle finestre restano quelli di Windows 11.
Il menu Start abbinato, a due colonne per 7 e XP, è **OGD Start**, che arriva con l'app.
Funziona con Windhawk 1.7.3 e con la 2.0.

## 1. Finestre (angoli e bordi)
Cambia angoli e bordi delle finestre di **tutti** i programmi nel punto in cui
Windows li disegna, `dwm.exe`, quindi senza entrare nei programmi stessi.
- **Angoli**: come Windows (arrotondati) oppure **squadrati**, come Windows 10.
- **Bordo**: come Windows, invisibile, **oro #OGD**, grigio #OGD o un colore tuo
  nel formato `#AARRGGBB` (AA = opacità, es. `#FFE8B84A`).
- Le finestre ingrandite restano senza bordo, come fa Windows.

**Importante:** Windhawk di solito non entra in `dwm.exe`. Questa parte funziona
solo se in *Windhawk > Impostazioni > Impostazioni avanzate* è attivo
l'inserimento nei processi critici di sistema (o `dwm.exe` è tra i processi
inclusi). Senza, le altre parti funzionano lo stesso.

## 2. Proprietà dei dischi (grafico #OGD)
Nelle **Proprietà** di un disco (scheda *Generale*) il cerchio blu di Windows
diventa un grafico #OGD:
- **Quadrante #OGD** (predefinito): 24 tacche su tre quarti di cerchio, tacche
  oro ogni 25%, un punto oro dove finisce lo spazio usato e la percentuale al centro;
- **Anello #OGD**: anello piatto con la percentuale al centro;
- **Torta piatta**, oppure la **torta 3D classica** di Windows XP.

Colori a **semaforo** secondo lo spazio usato: **verde** sotto il 30%, **blu**
fino al 50%, **giallo** fino al 65%, **giallo scuro** fino all'80%,
**arancio-rosso** fino al 90%, **rosso** quando resta meno del 10% libero.
In alternativa tutto blu o tutto oro #OGD (sempre rosso sotto il 10% libero).
Anche i quadratini della legenda usano gli stessi colori.

## 3. Barra (CPU, RAM e dischi sulla barra)
Un piccolo pannello #OGD sulla barra delle applicazioni, a sinistra dell'area
di notifica o sul bordo sinistro:
- **CPU** e **RAM** in percentuale, con una barretta sotto;
- lo **spazio libero dei dischi** che scegli (es. `C,G`), misurato davvero.

Le barrette diventano **rosse** oltre il 90% di CPU o RAM e quando un disco ha
meno del 10% libero. Il testo segue il tema chiaro/scuro di Windows e i clic
passano attraverso il pannello. È **spenta di partenza** perché l'orologio sul
desktop mostra già le stesse cose: accendila se la preferisci.

## 4. Orologio sul desktop
Un orologio #OGD sullo sfondo del desktop, **sotto tutte le finestre**:
- ora grande (oro #OGD, bianca o scura per gli sfondi chiari), con o senza secondi;
- data in italiano (es. *martedì 22 dicembre 2026*);
- **CPU e RAM** in uso, aggiornate ogni 2 secondi;
- lo **spazio dei dischi** che indichi (es. `C,E,G`): una riga per disco con i
  GB liberi su quelli totali e una barretta.

Si sceglie l'angolo dello schermo (o il centro), la distanza dal bordo e la
grandezza. I clic passano attraverso: non intralcia le icone del desktop. Se
dopo averlo acceso non compare subito, riavvia Esplora risorse.

## 5. Volume
Un'icona #OGD del volume nell'area delle notifiche, accanto all'orologio:
- un piccolo **quadrante a 10 tacche** che si riempie con il volume, con i
  colori a semaforo; tacche grigie e altoparlante barrato quando è muto;
- **rotellina** sopra l'icona: alza e abbassa (il passo si sceglie, 2% di
  partenza); **clic**: mixer del volume di Windows; **clic destro**: muto/attivo;
- si aggiorna da sola quando il volume cambia da tastiera o da un altro
  programma, e quando cambi casse o cuffie.

Windows 11 mette le icone nuove tra quelle nascoste (la freccina): per vederla
sempre, trascinala sulla barra. L'icona del volume di Windows resta: questa è
un'icona in più.

## 6. Stile (barra e pulsante Start)
Il motore di stile #OGD ridisegna la barra di Windows 11 nel tema scelto.
Con il tema Windows 10:
- fondo della barra **scuro**, **chiaro** oppure **nero e oro #OGD**;
- pulsanti della barra con l'evidenziazione **quadrata** che riempie il
  pulsante; menu e suggerimenti con angoli squadrati;
- la lineetta sotto i programmi aperti **piatta e sottile**, larga come il pulsante;
- sul pulsante Start il **logo #OGD** al posto di quello di Windows (quando
  OGD Modern Retro Theme ha messo il logo al suo posto; senza, il pulsante resta com'è);
- **il pulsante Start apre OGD Start** (lo Start #OGD in stile Windows 10 di
  OGD Modern Retro Theme). Il clic destro (menu Win+X) resta di Windows. Con
  l'interruttore in fondo a OGD Start scegli quale Start aprire; **Maiusc+clic**
  apre l'altro, una volta sola. Se OGD Start non è in esecuzione, il pulsante
  funziona come sempre.

Come funziona: usa l'interfaccia di diagnostica XAML di Windows (la stessa degli
strumenti per sviluppatori), vede gli elementi della barra man mano che
compaiono e ne cambia le proprietà; quando la parte si spegne rimette ogni
proprietà com'era. L'opzione *Salva la struttura della barra* serve solo per le prove.

## 7. Menu ed Esplora file (senza DLL)
Prende il posto della vecchia DLL di OGD RetroShell (`C:\Windows\dxgi.dll`):
fa le stesse cose da dentro Windhawk, e spegnendo la parte tutto torna com'era.
- **Finestre piatte** (finestre di explorer.exe): angoli del **tema** e niente
  effetto **Mica** per Esplora file, i dialoghi (Proprietà, Esegui, conferme) e
  la finestra di copia; angoli squadrati anche per **menu**, suggerimenti ed
  elenchi a discesa. Funziona anche senza l'inserimento nei processi critici,
  perché lavora dentro explorer.exe e non in dwm.exe.
- A scelta: bordo di 1 pixel nel **colore del tema**,
  finestre **senza animazione** di apertura e chiusura, barra del titolo della
  finestra attiva nel colore del tema, e le stesse regole per **tutte** le
  altre finestre di explorer.exe con barra del titolo.
- **Menu contestuale classico** (spento di partenza): con il tasto destro si apre
  subito il menu completo di Windows 10, senza "Mostra altre opzioni".
- **Barra multifunzione** (spenta di partenza): Esplora file usa la barra
  multifunzione (ribbon) di Windows 10 al posto della barra dei comandi.

Come funziona: Esplora file usa menu e barra vecchi quando quelli nuovi "non ci
sono"; la parte risponde *non registrato* solo a quelle richieste, e solo se
arrivano da shell32.dll o ExplorerFrame.dll. Menu classico e barra
multifunzione valgono per le finestre aperte **dopo** averli accesi; per il
desktop riavvia Esplora risorse. Se la vecchia DLL è ancora installata non
succede niente di male (fanno le stesse cose): l'app OGD Modern Retro Theme la può
togliere con la voce *Togli la vecchia DLL*.

## Prima di accenderlo
Spegni i mod che fanno le stesse cose, altrimenti si pestano i piedi:
*Disk Pie Chart*, *Mond Desktop Clock*, *Taskbar System Info*,
*Invisible Window Borders*, *Win10 Colored Borders* e **Windows 11 Taskbar
Styler** (cambierebbe le stesse proprietà della parte Stile). L'app
OGD Modern Retro Theme li spegne da sola quando applichi il tema.

## Funziona al meglio con l'app OGD Modern Retro Theme installata
Questo mod è una parte del tema #OGD. Da solo cambia finestre, barra, orologio,
dischi e volume; il tema completo (icone #OGD, sfondi #OGD, tema piatto,
**OGD Start**, logo #OGD sul pulsante Start, barre dello spazio sulle icone dei
dischi, Esplora file in stile Windows 10) si ha solo con **tutta l'app
OGD Modern Retro Theme installata**, cioè con il suo **setup**. L'app installa e accende
anche questo mod da sola, se Windhawk c'è (e installa Windhawk solo se glielo
chiedi tu). Il setup si scarica dalla pagina *Releases* del progetto:
[github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme/releases](https://github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme/releases)

## Per chi lo modifica
Generato da `Tools/Windhawk/Unisci-Mod.mjs` partendo dagli otto mod singoli in
`Windhawk/mods/`: correggi quelli e rigenera, non questo file. L'identificativo
resta `ogd-completo` (il nome di prima era *OGD Completo*), così chi lo ha già
installato riceve gli aggiornamenti e tiene le sue impostazioni.

## Link
- Autore: **OldGamerDarthy - #OGD Productions** - [github.com/OldGamerDarthyTv](https://github.com/OldGamerDarthyTv)
- Progetto **OGD Modern Retro Theme**: [github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme](https://github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme)

## Crediti
Codice #OGD Productions, GPL-3.0-or-later. Idee e punti di aggancio studiati
da altri mod di Windhawk: *Disable rounded corners* (ramensoftware, MIT),
*Window Border Customizer* (Lockframe, MIT), *Disk Pie Chart* (aubymori, MIT),
*Mond Desktop Clock* (Elmidin Mahmud, MIT), *Taskbar System Info* (GPL-3.0),
*Micrographics Taskbar Clock* (MIT). Il comportamento di Esplora file per menu
classico e barra multifunzione è documentato dal progetto ExplorerPatcher (qui
scritto da capo). Lo schema dei mod "strumento" è il codice
ufficiale di Windhawk (Ramen Software).
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
{{SETTINGS}}
*/
// ==/WindhawkModSettings==

// Generated by Tools/Windhawk/Unisci-Mod.mjs: edit the single mods in Windhawk/mods and regenerate.

{{INCLUDES}}
using namespace Gdiplus;

{{CODES}}
// ---------------- dispatcher ----------------

static bool g_running[{{COUNT}}];

static bool On(PCWSTR group) {
    return Wh_GetIntSetting(L"%s.attivo", group) != 0;
}

static bool IsProcess(PCWSTR exe) {
    WCHAR path[MAX_PATH];
    DWORD n = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (!n || n == MAX_PATH) return false;
    PCWSTR name = wcsrchr(path, L'\\');
    return _wcsicmp(name ? name + 1 : path, exe) == 0;
}

BOOL Wh_ModInit() {
    if (IsProcess(L"dwm.exe")) {
{{INIT_DWM}}    } else if (IsProcess(L"explorer.exe")) {
{{INIT_EXPLORER}}    }
    return TRUE;
}

void Wh_ModAfterInit() {
{{AFTER}}}

// Any change (a switch or an option) reloads the mod, so the parts start and stop cleanly.
BOOL Wh_ModSettingsChanged(BOOL* bReload) {
    *bReload = TRUE;
    return TRUE;
}

void Wh_ModUninit() {
{{UNINIT}}}
