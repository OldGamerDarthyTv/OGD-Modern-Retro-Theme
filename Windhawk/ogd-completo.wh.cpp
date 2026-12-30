// ==WindhawkMod==
// @id              ogd-completo
// @name            OGD Modern Retro Theme
// @description     Il tema #OGD per Windows 11 in un mod solo: quattro temi (Windows 10, 8, 7 e XP) per barra, Start e finestre, menu classico, orologio sul desktop, dischi e volume #OGD
// @version         2.0.1.12-dev
// @author          #OGD Productions
// @github          https://github.com/OldGamerDarthyTv
// @homepage        https://github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme
// @include         dwm.exe
// @include         explorer.exe
// @architecture    x86-64
// @compilerOptions -lgdi32 -luser32 -lshell32 -lgdiplus -ladvapi32 -lole32 -loleaut32 -lruntimeobject -ldwmapi -luuid -lcomctl32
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
| Stile | explorer.exe, solo il processo della barra | Barra e pulsante Start nel tema scelto, Start che apre OGD Start (anche con la barra di ExplorerPatcher) |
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
**OGD Start**, Proprietà del computer con il logo #OGD, barre dello spazio sulle icone dei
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
- tema: app
  $name: Tema
  $description: >-
    "Quello scelto nell'app" segue la scelta fatta in OGD Modern Retro Theme o in
    OGD Start e cambia al volo, senza ricompilare. Senza una scelta vale Windows 10.
  $options:
  - app: Quello scelto nell'app o in OGD Start
  - win10: Windows 10
  - win8: Windows 8
  - win7: Windows 7
  - winxp: Windows XP
- finestre:
  - attivo: true
    $name: Attiva questa parte
  - angoli: squadrati
    $name: Angoli delle finestre
    $options:
    - windows: Come Windows (arrotondati)
    - squadrati: Squadrati (#OGD)
  - bordo: oro
    $name: Bordo delle finestre
    $options:
    - windows: Come Windows
    - invisibile: Invisibile
    - oro: Oro #OGD
    - grigio: Grigio #OGD
    - personalizzato: Colore personalizzato
  - colore: "#FFE8B84A"
    $name: Colore personalizzato
    $description: Formato #AARRGGBB (AA = opacità). Usato solo con "Colore personalizzato".
  $name: Finestre (angoli e bordi, in dwm.exe)
- dischi:
  - attivo: true
    $name: Attiva questa parte
  - stile: quadrante
    $name: Stile del grafico
    $options:
    - quadrante: Quadrante #OGD a tacche
    - anello: Anello #OGD con percentuale
    - torta: Torta piatta
    - classico: Torta 3D classica (Windows XP)
  - colore: semaforo
    $name: Colore dello spazio usato
    $options:
    - semaforo: "Semaforo: verde, blu, giallo, giallo scuro, arancio, rosso"
    - blu: Blu (come le barre di Windows)
    - oro: Oro #OGD
  - percentuale: true
    $name: Percentuale al centro (anello e quadrante)
  $name: Proprieta dei dischi (grafico #OGD)
- barra:
  - attivo: false
    $name: Attiva questa parte
  - posizione: notifiche
    $name: Posizione
    $options:
    - notifiche: A sinistra dell'area di notifica
    - sinistra: Bordo sinistro della barra
  - cpu: true
    $name: Mostra la CPU
  - ram: true
    $name: Mostra la RAM
  - dischi: "C"
    $name: Dischi da mostrare
    $description: Lettere separate da virgola (es. C,G). Vuoto = nessun disco.
  - secondi: 2
    $name: Aggiornamento (secondi)
  - margine: 8
    $name: Distanza dal riferimento (px a 100%)
  $name: Barra delle applicazioni (CPU, RAM, dischi)
- desktop:
  - attivo: true
    $name: Attiva questa parte
  - posizione: altoDestra
    $name: Posizione
    $options:
    - altoDestra: In alto a destra
    - altoSinistra: In alto a sinistra
    - bassoDestra: In basso a destra
    - bassoSinistra: In basso a sinistra
    - centro: Al centro
  - margine: 48
    $name: Distanza dal bordo dello schermo (px a 100%)
  - scala: 100
    $name: Grandezza (%)
  - colori: ogd
    $name: Colori
    $options:
    - ogd: "#OGD (ora oro, testo bianco)"
    - chiaro: Bianco
    - scuro: Scuro (per sfondi chiari)
  - secondi: false
    $name: Mostra i secondi
  - data: true
    $name: Mostra la data
  - cpu: true
    $name: Mostra la CPU in uso
  - ram: true
    $name: Mostra la RAM in uso
  - dischi: "C"
    $name: Dischi da mostrare
    $description: Lettere separate da virgola (es. C,E,G). Vuoto = nessun disco.
  $name: Orologio sul desktop
- volume:
  - attivo: true
    $name: Attiva questa parte
  - passo: 2
    $name: Passo della rotellina (%)
    $description: Di quanto cambia il volume a ogni scatto della rotellina.
  $name: Icona del volume nella barra
- stile:
  - attivo: true
    $name: Attiva questa parte
  - variante: scuro
    $name: Colori della barra (solo tema Windows 10)
    $options:
    - scuro: Scuro
    - chiaro: Chiaro
    - ogd: Nero e oro OGD
  - startOgd: true
    $name: Il pulsante Start apre OGD Start
    $description: >-
      Con il clic sinistro sul pulsante Start si apre direttamente OGD Start, senza
      passare dallo Start di Windows. Il clic destro (menu Win+X) resta di Windows.
      Vale anche per la barra di ExplorerPatcher. Se OGD Start non e in esecuzione,
      il pulsante funziona come sempre. Con
      l'interruttore in fondo a OGD Start si sceglie quale Start aprire; Maiusc+clic
      apre l'altro, una volta.
  - albero: false
    $name: Salva la struttura della barra (diagnosi)
    $description: >-
      Scrive in %LOCALAPPDATA%\OGD\RetroShell\Stile l'elenco degli elementi che
      il motore vede. Serve solo per le prove.
  $name: Stile della barra nel tema scelto (motore OGD)
- menu:
  - attivo: true
    $name: Attiva questa parte
  - piatte: true
    $name: Finestre, dialoghi e menu di Esplora file piatti
    $description: >-
      Niente effetto Mica e angoli del tema: squadrati con Windows 10 e 8,
      arrotondati con Windows 7 e XP.
  - bordo: true
    $name: Bordo di 1 pixel nel colore del tema
  - istantanee: true
    $name: Finestre senza animazione di apertura e chiusura
  - titolo: true
    $name: Barra del titolo della finestra attiva nel colore del tema
  - ovunque: true
    $name: Anche le altre finestre di explorer.exe con barra del titolo
  - menuClassico: false
    $name: Menu contestuale classico (tasto destro) di Windows 10
    $description: >-
      Vale per le finestre aperte dopo averlo acceso; per il desktop riavvia
      Esplora risorse.
  - multifunzione: false
    $name: Barra multifunzione (ribbon) di Windows 10 in Esplora file
    $description: Vale per le finestre di Esplora file aperte dopo averla accesa.
  $name: Menu ed Esplora file (finestre piatte, menu classico, barra multifunzione)
- spazio:
  - attivo: true
    $name: Attiva questa parte
  - testo: true
    $name: Scrivi anche i GB
    $description: Spento, resta solo la barretta colorata.
  $name: Spazio del disco nelle finestre di Esplora file (in basso a destra)
*/
// ==/WindhawkModSettings==

// Generated by Tools/Windhawk/Unisci-Mod.mjs: edit the single mods in Windhawk/mods and regenerate.

#include <windhawk_utils.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <commctrl.h>
#include <cstdio>
#include <cwchar>
#include <dwmapi.h>
#include <endpointvolume.h>
#include <gdiplus.h>
#include <gdiplus/gdiplus.h>
#include <iterator>
#include <map>
#include <memory>
#include <mmdeviceapi.h>
#include <mutex>
#include <objbase.h>
#include <ocidl.h>
#include <psapi.h>
#include <shellapi.h>
#include <shlobj.h>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <windows.h>
#include <xamlom.h>

#undef GetCurrentTime
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.UI.Input.h>
#include <winrt/Windows.UI.Xaml.Automation.h>
#include <winrt/Windows.UI.Xaml.Controls.h>
#include <winrt/Windows.UI.Xaml.Input.h>
#include <winrt/Windows.UI.Xaml.Markup.h>
#include <winrt/Windows.UI.Xaml.Media.h>
#include <winrt/Windows.UI.Xaml.Shapes.h>
#include <winrt/Windows.UI.Xaml.h>
#include <winrt/Windows.UI.h>
#include <winrt/base.h>

using namespace Gdiplus;

namespace Finestre {
// DWM's colour (D3DCOLORVALUE): floats 0..1.
struct OgdColor {
    float r, g, b, a;
};

enum class Corners { Windows, Square };
enum class Border { Windows, Invisible, Gold, Grey, Custom };

static std::atomic<int> g_corners{(int)Corners::Square};
static std::atomic<int> g_border{(int)Border::Gold};
static OgdColor g_custom{0.909f, 0.722f, 0.290f, 1.0f};
static SRWLOCK g_lock = SRWLOCK_INIT;

static bool ParseArgb(const wchar_t* text, OgdColor* out) {
    if (!text || text[0] != L'#') return false;
    size_t n = wcslen(text + 1);
    if (n != 6 && n != 8) return false;
    unsigned long v = wcstoul(text + 1, nullptr, 16);
    unsigned a = n == 8 ? (v >> 24) & 0xFF : 0xFF;
    out->a = a / 255.0f;
    out->r = ((v >> 16) & 0xFF) / 255.0f;
    out->g = ((v >> 8) & 0xFF) / 255.0f;
    out->b = (v & 0xFF) / 255.0f;
    return true;
}

static void LoadSettings() {
    PCWSTR c = Wh_GetStringSetting(L"finestre.angoli");
    g_corners = (c && wcscmp(c, L"windows") == 0) ? (int)Corners::Windows : (int)Corners::Square;
    Wh_FreeStringSetting(c);

    PCWSTR b = Wh_GetStringSetting(L"finestre.bordo");
    Border border = Border::Gold;
    if (b) {
        if (wcscmp(b, L"windows") == 0) border = Border::Windows;
        else if (wcscmp(b, L"invisibile") == 0) border = Border::Invisible;
        else if (wcscmp(b, L"grigio") == 0) border = Border::Grey;
        else if (wcscmp(b, L"personalizzato") == 0) border = Border::Custom;
    }
    Wh_FreeStringSetting(b);

    PCWSTR hex = Wh_GetStringSetting(L"finestre.colore");
    OgdColor parsed;
    AcquireSRWLockExclusive(&g_lock);
    if (ParseArgb(hex, &parsed)) g_custom = parsed;
    ReleaseSRWLockExclusive(&g_lock);
    Wh_FreeStringSetting(hex);
    g_border = (int)border;
    Wh_Log(L"angoli=%d bordo=%d", g_corners.load(), g_border.load());
}

// ---- corners: CTopLevelWindow::GetEffectiveCornerStyle ----
// 0 = not rounded (the value "Disable rounded corners" returns).
using GetEffectiveCornerStyle_t = int(WINAPI*)(void* pThis);
static GetEffectiveCornerStyle_t GetEffectiveCornerStyle_Original;
static int WINAPI GetEffectiveCornerStyle_Hook(void* pThis) {
    if (g_corners == (int)Corners::Square) return 0;
    return GetEffectiveCornerStyle_Original(pThis);
}

// ---- border colour: CWindowBorder::SetBorderParameters ----
using SetBorderParameters_t = long(WINAPI*)(void* pThis, const RECT& rect, float radius, int dpi,
                                            const OgdColor& color, int borderStyle, int shadowStyle);
static SetBorderParameters_t SetBorderParameters_Original;
static long WINAPI SetBorderParameters_Hook(void* pThis, const RECT& rect, float radius, int dpi,
                                            const OgdColor& color, int borderStyle, int shadowStyle) {
    int mode = g_border;
    // Windows' own colour, and maximized windows (DWM passes a transparent border): untouched.
    if (mode == (int)Border::Windows || color.a <= 0.001f) {
        return SetBorderParameters_Original(pThis, rect, radius, dpi, color, borderStyle, shadowStyle);
    }
    OgdColor c;
    switch (mode) {
        case (int)Border::Invisible: c = {0.0f, 0.0f, 0.0f, 0.0f}; break;
        case (int)Border::Grey: c = {0x2A / 255.0f, 0x2A / 255.0f, 0x36 / 255.0f, 1.0f}; break;   // #2A2A36
        case (int)Border::Custom:
            AcquireSRWLockShared(&g_lock);
            c = g_custom;
            ReleaseSRWLockShared(&g_lock);
            break;
        default: c = {0xE8 / 255.0f, 0xB8 / 255.0f, 0x4A / 255.0f, 1.0f}; break;                   // #E8B84A
    }
    return SetBorderParameters_Original(pThis, rect, radius, dpi, c, borderStyle, shadowStyle);
}

// Translucent/invisible colours need DWM to stop forcing an opaque edge.
using EdgeBorderMustBeOpaque_t = int(WINAPI*)(void* pThis);
static EdgeBorderMustBeOpaque_t EdgeBorderMustBeOpaque_Original;
static int WINAPI EdgeBorderMustBeOpaque_Hook(void* pThis) {
    if (g_border == (int)Border::Windows) return EdgeBorderMustBeOpaque_Original(pThis);
    return 0;
}

// Every window redraws its frame (colour change notice), so a new setting shows at once.
static void Redraw() {
    PostMessageW(HWND_BROADCAST, WM_DWMCOLORIZATIONCOLORCHANGED, 0, 0);
}

BOOL Init() {
    LoadSettings();
    HMODULE udwm = LoadLibraryW(L"uDWM.dll");
    if (!udwm) {
        Wh_Log(L"uDWM.dll non caricata: questo mod va incluso solo in dwm.exe");
        return FALSE;
    }
    WindhawkUtils::SYMBOL_HOOK udwmDllHooks[] = {
        {{LR"(private: enum CORNER_STYLE __cdecl CTopLevelWindow::GetEffectiveCornerStyle(void))"},
         (void**)&GetEffectiveCornerStyle_Original, (void*)GetEffectiveCornerStyle_Hook, true},
        {{LR"(public: long __cdecl CWindowBorder::SetBorderParameters(struct tagRECT const &,float,int,struct _D3DCOLORVALUE const &,enum CWindowBorder::BorderStyle,enum CWindowBorder::ShadowStyle))"},
         (void**)&SetBorderParameters_Original, (void*)SetBorderParameters_Hook, true},
        {{LR"(private: int __cdecl CTopLevelWindow::EdgeBorderMustBeOpaque(void))",
          LR"(private: int __cdecl CTopLevelWindow::EdgeBorderMustBeOpaque(void)const )"},
         (void**)&EdgeBorderMustBeOpaque_Original, (void*)EdgeBorderMustBeOpaque_Hook, true},
    };
    if (!WindhawkUtils::HookSymbols(udwm, udwmDllHooks, ARRAYSIZE(udwmDllHooks))) {
        Wh_Log(L"simboli di uDWM non trovati: questa versione di Windows non e supportata");
        return FALSE;
    }
    Wh_Log(L"angoli %s, bordo %s", GetEffectiveCornerStyle_Original ? L"ok" : L"NON agganciati",
           SetBorderParameters_Original ? L"ok" : L"NON agganciato");
    return TRUE;
}

void AfterInit() {
    Redraw();
}

void SettingsChanged() {
    LoadSettings();
    Redraw();
}

void Uninit() {
    Redraw();
}
}  // namespace Finestre

namespace Dischi {
enum class Style { Gauge, Ring, Pie, Classic };

static struct {
    Style style = Style::Gauge;
    bool gold = false;
    bool traffic = true;
    bool percent = true;
} g;

// Control ids of the drive property page (shell32), as in the Windows sources.
constexpr int kIdUsedColor = 0x3840 + 0x03;
constexpr int kIdFreeColor = 0x3840 + 0x04;
constexpr int kIdCacheColor = 697;

constexpr COLORREF kBlue = RGB(0x26, 0xA0, 0xDA);
constexpr COLORREF kGold = RGB(0xE8, 0xB8, 0x4A);
constexpr COLORREF kRed = RGB(0xDA, 0x26, 0x26);
constexpr COLORREF kGreen = RGB(0x3B, 0xAA, 0x4A);
constexpr COLORREF kYellow = RGB(0xF0, 0xC4, 0x1B);
constexpr COLORREF kDarkYellow = RGB(0xD9, 0x96, 0x00);
constexpr COLORREF kOrangeRed = RGB(0xE8, 0x5A, 0x24);
constexpr COLORREF kFree = RGB(0xE6, 0xE6, 0xE6);
constexpr COLORREF kEdge = RGB(0x8C, 0x8C, 0x8C);

// The last value drawn in each properties page (+ 1, 0 = none yet): its legend squares follow it. 2.0.1.3: one per page,
// or two drives open together would take each other's colour.
static constexpr wchar_t kPer1000Prop[] = L"OGD.Dischi.Usato";
static DWORD LastPer1000(HWND page) {
    DWORD v = (DWORD)(UINT_PTR)GetPropW(page, kPer1000Prop);
    return v ? v - 1 : 0;
}

static COLORREF UsedColor(DWORD per1000) {
    if (per1000 > 900) return kRed;   // less than 10% free, like the bars on the drive icons
    if (g.traffic) {   // used: under 30% green, 30-50% blue, 50-65% yellow, 65-80% dark yellow, 80-90% orange red, over 90% red
        if (per1000 < 300) return kGreen;
        if (per1000 < 500) return kBlue;
        if (per1000 < 650) return kYellow;
        if (per1000 < 800) return kDarkYellow;
        return kOrangeRed;
    }
    return g.gold ? kGold : kBlue;
}

static void LoadSettings() {
    PCWSTR s = Wh_GetStringSetting(L"dischi.stile");
    g.style = Style::Gauge;
    if (s && wcscmp(s, L"anello") == 0) g.style = Style::Ring;
    else if (s && wcscmp(s, L"torta") == 0) g.style = Style::Pie;
    else if (s && wcscmp(s, L"classico") == 0) g.style = Style::Classic;
    Wh_FreeStringSetting(s);
    PCWSTR c = Wh_GetStringSetting(L"dischi.colore");
    g.gold = c && wcscmp(c, L"oro") == 0;
    g.traffic = !c || !*c || wcscmp(c, L"semaforo") == 0;
    Wh_FreeStringSetting(c);
    g.percent = Wh_GetIntSetting(L"dischi.percentuale") != 0;
}

// ---- drawing: 4x supersampled, then reduced with HALFTONE (smooth edges with plain GDI) ----
static void Solid(HDC dc, COLORREF fill, COLORREF line) {
    SelectObject(dc, GetStockObject(DC_BRUSH));
    SelectObject(dc, GetStockObject(DC_PEN));
    SetDCBrushColor(dc, fill);
    SetDCPenColor(dc, line);
}

// Used slice: from 12 o'clock, clockwise. GDI's Pie goes counter-clockwise from the first radial.
static void UsedSlice(HDC dc, int l, int t, int r, int b, double frac) {
    if (frac <= 0.0005) return;
    if (frac >= 0.9995) { Ellipse(dc, l, t, r, b); return; }
    const double pi = 3.14159265358979323846;
    double cx = (l + r) / 2.0, cy = (t + b) / 2.0, R = (r - l) * 2.0;
    double a0 = pi / 2 - 2 * pi * frac, a1 = pi / 2;
    Pie(dc, l, t, r, b, (int)std::lround(cx + R * std::cos(a0)), (int)std::lround(cy - R * std::sin(a0)),
        (int)std::lround(cx + R * std::cos(a1)), (int)std::lround(cy - R * std::sin(a1)));
}

// ---- Quadrante #OGD: 270 degrees made of 24 segments, gold reference ticks inside, gold dot where the used space ends ----
// Angles in degrees on screen (y down): 0 = 3 o'clock, growing clockwise; the dial starts at 135 (bottom left).
constexpr int kSegments = 24;
constexpr double kStart = 135.0, kSpan = 270.0;

static POINT OnCircle(double cx, double cy, double R, double deg) {
    double a = deg * 3.14159265358979323846 / 180.0;
    return POINT{(LONG)std::lround(cx + R * std::cos(a)), (LONG)std::lround(cy + R * std::sin(a))};
}

static HPEN GeoPen(int width, COLORREF c, DWORD cap) {
    LOGBRUSH lb{BS_SOLID, c, 0};
    return ExtCreatePen(PS_GEOMETRIC | PS_SOLID | cap | PS_JOIN_ROUND, width < 1 ? 1 : width, &lb, 0, nullptr);
}

static void DrawGauge(HDC dc, double cx, double cy, int d, int k, double frac, COLORREF used, COLORREF back) {
    int th = d * 11 / 100;                                // segment thickness
    int dr = th * 62 / 100;                               // radius of the end dot
    double R = d / 2.0 - dr - 2 * k;                      // centre line of the segments: the dot stays inside
    double step = kSpan / kSegments, gap = 3.0;           // degrees
    int lit = (int)std::lround(frac * kSegments);
    if (frac > 0.0005 && lit == 0) lit = 1;
    SetArcDirection(dc, AD_CLOCKWISE);
    SelectObject(dc, GetStockObject(NULL_BRUSH));
    HPEN on = GeoPen(th, used, PS_ENDCAP_FLAT), off = GeoPen(th, kFree, PS_ENDCAP_FLAT);
    HGDIOBJ old = SelectObject(dc, off);
    for (int i = 0; i < kSegments; i++) {
        double a0 = kStart + i * step + gap / 2, a1 = kStart + (i + 1) * step - gap / 2;
        SelectObject(dc, i < lit ? on : off);
        POINT p0 = OnCircle(cx, cy, R, a0), p1 = OnCircle(cx, cy, R, a1);
        Arc(dc, (int)std::lround(cx - R), (int)std::lround(cy - R), (int)std::lround(cx + R), (int)std::lround(cy + R),
            p0.x, p0.y, p1.x, p1.y);
    }
    // Gold ticks every 25%, just inside the dial.
    HPEN tick = GeoPen(th / 5 > 2 * k ? th / 5 : 2 * k, kGold, PS_ENDCAP_ROUND);
    SelectObject(dc, tick);
    double r0 = R - th * 1.05, r1 = R - th * 0.75;
    for (int i = 0; i <= 4; i++) {
        double a = kStart + i * kSpan / 4;
        POINT p0 = OnCircle(cx, cy, r0, a), p1 = OnCircle(cx, cy, r1, a);
        MoveToEx(dc, p0.x, p0.y, nullptr);
        LineTo(dc, p1.x, p1.y);
    }
    // Dot at the end of the used part: white with a gold edge, visible on green, yellow and red alike.
    (void)back;
    HPEN ring = GeoPen(th / 4 > k ? th / 4 : k, kGold, PS_ENDCAP_ROUND);
    SelectObject(dc, ring);
    SelectObject(dc, GetStockObject(DC_BRUSH));
    SetDCBrushColor(dc, RGB(0xFF, 0xFF, 0xFF));
    POINT c = OnCircle(cx, cy, R, kStart + lit * step);
    Ellipse(dc, c.x - dr, c.y - dr, c.x + dr, c.y + dr);
    SelectObject(dc, old);
    DeleteObject(on); DeleteObject(off); DeleteObject(tick); DeleteObject(ring);
}

// Text drawn after the reduction, at screen size: ClearType stays sharp.
static void GaugeText(HDC dc, int w, int h, int dOut, DWORD per1000, HFONT font, bool gauge) {
    LOGFONTW lf{};
    if (!GetObjectW(font ? font : GetStockObject(DEFAULT_GUI_FONT), sizeof(lf), &lf)) return;
    lf.lfQuality = CLEARTYPE_QUALITY;
    LOGFONTW big = lf;
    big.lfHeight = -(dOut * (gauge ? 24 : 18) / 100);
    big.lfWeight = FW_SEMIBOLD;
    big.lfWidth = 0;
    HFONT fBig = CreateFontIndirectW(&big);
    wchar_t text[16];
    swprintf(text, 16, L"%u%%", (unsigned)((per1000 + 5) / 10));
    SetBkMode(dc, TRANSPARENT);
    HGDIOBJ old = SelectObject(dc, fBig);
    SetTextColor(dc, per1000 > 900 ? kRed : GetSysColor(COLOR_WINDOWTEXT));
    RECT tr{0, 0, w, h};
    if (gauge) tr.top -= dOut * 4 / 100, tr.bottom -= dOut * 4 / 100;
    DrawTextW(dc, text, -1, &tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    if (gauge) {
        LOGFONTW small = lf;
        small.lfHeight = -(dOut * 9 / 100 > 10 ? dOut * 9 / 100 : 10);
        small.lfWidth = 0;
        HFONT fSmall = CreateFontIndirectW(&small);
        SelectObject(dc, fSmall);
        SetTextColor(dc, GetSysColor(COLOR_GRAYTEXT));
        RECT ur{0, h / 2 + dOut * 12 / 100, w, h / 2 + dOut * 26 / 100};
        DrawTextW(dc, L"usato", -1, &ur, DT_CENTER | DT_TOP | DT_SINGLELINE | DT_NOPREFIX);
        SelectObject(dc, old);
        DeleteObject(fSmall);
    }
    SelectObject(dc, old);
    DeleteObject(fBig);
}

static void DrawOgdChart(HDC target, const RECT& rc, DWORD per1000, HFONT font) {
    int w = rc.right - rc.left, h = rc.bottom - rc.top;
    if (w < 8 || h < 8) return;
    const int k = 4;
    COLORREF back = GetPixel(target, rc.left + 1, rc.top + 1);   // the page's own background
    if (back == CLR_INVALID) back = GetSysColor(COLOR_WINDOW);

    HDC mem = CreateCompatibleDC(target);
    HBITMAP bmp = CreateCompatibleBitmap(target, w * k, h * k);
    HGDIOBJ oldBmp = SelectObject(mem, bmp);
    RECT all{0, 0, w * k, h * k};
    SetDCBrushColor(mem, back);
    FillRect(mem, &all, (HBRUSH)GetStockObject(DC_BRUSH));

    int d = (h < w ? h : w) * k - 2 * k;                 // circle diameter
    int l = (w * k - d) / 2, t = (h * k - d) / 2, r = l + d, b = t + d;
    double frac = per1000 / 1000.0;
    COLORREF used = UsedColor(per1000);

    if (g.style == Style::Gauge) {
        DrawGauge(mem, (l + r) / 2.0, (t + b) / 2.0, d, k, frac, used, back);
    } else {
        Solid(mem, kFree, kFree);
        Ellipse(mem, l, t, r, b);
        Solid(mem, used, used);
        UsedSlice(mem, l, t, r, b, frac);
    }
    if (g.style == Style::Ring) {
        int th = d * 22 / 100;                           // ring thickness
        Solid(mem, back, back);
        Ellipse(mem, l + th, t + th, r - th, b - th);
    }

    HDC out = CreateCompatibleDC(target);
    HBITMAP outBmp = CreateCompatibleBitmap(target, w, h);
    HGDIOBJ oldOut = SelectObject(out, outBmp);
    SetStretchBltMode(out, HALFTONE);
    SetBrushOrgEx(out, 0, 0, nullptr);
    StretchBlt(out, 0, 0, w, h, mem, 0, 0, w * k, h * k, SRCCOPY);

    if ((g.style == Style::Ring || g.style == Style::Gauge) && g.percent)
        GaugeText(out, w, h, d / k, per1000, font, g.style == Style::Gauge);
    BitBlt(target, rc.left, rc.top, w, h, out, 0, 0, SRCCOPY);

    SelectObject(out, oldOut);
    DeleteObject(outBmp);
    DeleteDC(out);
    SelectObject(mem, oldBmp);
    DeleteObject(bmp);
    DeleteDC(mem);
}

// ---- hooks ----

// Windows' 3D pie (wpdshext.dll), used for the classic style.
using DrawPie3D_t = void(__fastcall*)(HDC, LPCRECT, UINT, UINT, const unsigned long*);
static DrawPie3D_t g_drawPie3D;

// shell32 DrawPie: the chart of the General page.
using DrawPie_t = int(__fastcall*)(HDC, LPRECT, DWORD, DWORD);
static DrawPie_t DrawPie_Original;
static int __fastcall DrawPie_Hook(HDC hdc, LPRECT prc, DWORD per1000, DWORD perCache1000) {
    if (per1000 > 1000) per1000 = 1000;
    HWND wnd = WindowFromDC(hdc);
    HWND parent = wnd ? GetParent(wnd) : nullptr;
    if (!parent) return DrawPie_Original(hdc, prc, per1000, perCache1000);
    SetPropW(parent, kPer1000Prop, (HANDLE)(UINT_PTR)(per1000 + 1));   // a number, nothing to free

    HDC pdc = GetDC(parent);
    if (!pdc) return DrawPie_Original(hdc, prc, per1000, perCache1000);
    RECT rc;
    GetWindowRect(wnd, &rc);
    MapWindowPoints(HWND_DESKTOP, parent, (LPPOINT)&rc, 2);
    int dpiX = GetDeviceCaps(pdc, LOGPIXELSX), dpiY = GetDeviceCaps(pdc, LOGPIXELSY);
    // The pie control is narrower than the space it owns on the page (same margins Windows XP used).
    rc.left -= MulDiv(39, dpiX, 96);
    rc.right += MulDiv(26, dpiX, 96);
    rc.bottom += MulDiv(5, dpiY, 96);

    if (g.style == Style::Classic && g_drawPie3D) {
        g_drawPie3D(pdc, &rc, per1000, (rc.bottom - rc.top) / 6, nullptr);
    } else {
        HFONT font = (HFONT)SendMessageW(parent, WM_GETFONT, 0, 0);
        DrawOgdChart(pdc, rc, per1000, font);
    }
    ReleaseDC(parent, pdc);
    // The used/free legend squares are redrawn with the matching colour.
    InvalidateRect(GetDlgItem(parent, kIdUsedColor), nullptr, TRUE);
    return 0;
}

// The legend squares (owner-drawn).
using DrvPrshtDrawItem_t = void(__fastcall*)(void*, LPDRAWITEMSTRUCT);
static DrvPrshtDrawItem_t DrvPrshtDrawItem_Original;
static void __fastcall DrvPrshtDrawItem_Hook(void* page, LPDRAWITEMSTRUCT di) {
    COLORREF c;
    switch (di->CtlID) {
        case kIdUsedColor: case kIdCacheColor: c = UsedColor(LastPer1000(GetParent(di->hwndItem))); break;
        case kIdFreeColor: c = kFree; break;
        default: DrvPrshtDrawItem_Original(page, di); return;
    }
    SetDCBrushColor(di->hDC, c);
    FillRect(di->hDC, &di->rcItem, (HBRUSH)GetStockObject(DC_BRUSH));
    SetDCBrushColor(di->hDC, kEdge);
    FrameRect(di->hDC, &di->rcItem, (HBRUSH)GetStockObject(DC_BRUSH));
}

BOOL Init() {
    LoadSettings();

    // Optional: without it the classic style falls back to the #OGD pie.
    if (HMODULE wpd = LoadLibraryExW(L"wpdshext.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32)) {
        WindhawkUtils::SYMBOL_HOOK wpdshextDllHooks[] = {
            {{LR"(void __cdecl _DrawPie(struct HDC__ *,struct tagRECT const *,unsigned int,unsigned int,unsigned long const *))"},
             (void**)&g_drawPie3D, nullptr, true},
        };
        WindhawkUtils::HookSymbols(wpd, wpdshextDllHooks, ARRAYSIZE(wpdshextDllHooks));
    }

    HMODULE shell32 = LoadLibraryExW(L"shell32.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!shell32) return FALSE;
    WindhawkUtils::SYMBOL_HOOK shell32DllHooks[] = {
        {{LR"(void __cdecl _DrvPrshtDrawItem(struct DRIVEPROPSHEETPAGE const *,struct tagDRAWITEMSTRUCT const *))"},
         (void**)&DrvPrshtDrawItem_Original, (void*)DrvPrshtDrawItem_Hook, false},
        {{L"DrawPie"}, (void**)&DrawPie_Original, (void*)DrawPie_Hook, false},
    };
    if (!WindhawkUtils::HookSymbols(shell32, shell32DllHooks, ARRAYSIZE(shell32DllHooks))) {
        Wh_Log(L"simboli di shell32 non trovati: questa versione di Windows non e supportata");
        return FALSE;
    }
    Wh_Log(L"pronto: stile %d, torta 3D %s", (int)g.style, g_drawPie3D ? L"disponibile" : L"non trovata");
    return TRUE;
}

void SettingsChanged() {
    LoadSettings();
}
}  // namespace Dischi

namespace Barra {
struct Settings {
    bool nearTray = true;
    bool cpu = true, ram = true;
    std::vector<wchar_t> drives;
    int seconds = 2;
    int margin = 8;
};
static Settings g_s;
static SRWLOCK g_lock = SRWLOCK_INIT;

static void LoadSettings() {
    Settings s;
    PCWSTR v = Wh_GetStringSetting(L"barra.posizione");
    s.nearTray = !(v && wcscmp(v, L"sinistra") == 0);
    Wh_FreeStringSetting(v);
    s.cpu = Wh_GetIntSetting(L"barra.cpu") != 0;
    s.ram = Wh_GetIntSetting(L"barra.ram") != 0;
    v = Wh_GetStringSetting(L"barra.dischi");
    for (const wchar_t* p = v; p && *p; p++) {
        wchar_t c = towupper(*p);
        if (c >= L'A' && c <= L'Z' && std::find(s.drives.begin(), s.drives.end(), c) == s.drives.end()) s.drives.push_back(c);
    }
    Wh_FreeStringSetting(v);
    s.seconds = std::clamp(Wh_GetIntSetting(L"barra.secondi"), 1, 60);
    s.margin = std::clamp(Wh_GetIntSetting(L"barra.margine"), 0, 400);
    AcquireSRWLockExclusive(&g_lock);
    g_s = s;
    ReleaseSRWLockExclusive(&g_lock);
}

// ---------------- measurements ----------------

static ULONGLONG Ft(const FILETIME& f) { return ((ULONGLONG)f.dwHighDateTime << 32) | f.dwLowDateTime; }
static ULONGLONG g_idle, g_total;

static int CpuPercent() {
    FILETIME idle, kernel, user;
    if (!GetSystemTimes(&idle, &kernel, &user)) return -1;
    ULONGLONG i = Ft(idle), t = Ft(kernel) + Ft(user);   // kernel time includes idle time
    int pct = -1;
    if (g_total && t > g_total) pct = (int)(100 - (i - g_idle) * 100 / (t - g_total));
    g_idle = i; g_total = t;
    return std::clamp(pct, -1, 100);
}

static int RamPercent() {
    MEMORYSTATUSEX m{sizeof(m)};
    return GlobalMemoryStatusEx(&m) ? (int)m.dwMemoryLoad : -1;
}

struct Item { std::wstring label, value; float fill; bool red; };

static std::vector<Item> Measure(const Settings& s) {
    std::vector<Item> out;
    wchar_t buf[48];
    int cpu = CpuPercent();   // always sampled, so the next reading has a baseline
    if (s.cpu) {
        if (cpu >= 0) swprintf(buf, 48, L"%d%%", cpu); else wcscpy(buf, L"--");
        out.push_back({L"CPU", buf, cpu < 0 ? 0 : cpu / 100.0f, cpu > 90});
    }
    if (s.ram) {
        int r = RamPercent();
        if (r >= 0) swprintf(buf, 48, L"%d%%", r); else wcscpy(buf, L"--");
        out.push_back({L"RAM", buf, r < 0 ? 0 : r / 100.0f, r > 90});
    }
    for (wchar_t l : s.drives) {
        wchar_t root[] = {l, L':', L'\\', 0}, label[] = {l, L':', 0};
        ULARGE_INTEGER avail{}, total{}, freeAll{};
        if (GetDiskFreeSpaceExW(root, &avail, &total, &freeAll) && total.QuadPart) {
            double gb = avail.QuadPart / 1073741824.0;
            if (gb >= 1000) swprintf(buf, 48, L"%.1f TB", gb / 1024); else swprintf(buf, 48, L"%.0f GB", gb);
            out.push_back({label, buf, (float)((total.QuadPart - avail.QuadPart) / (double)total.QuadPart),
                           avail.QuadPart * 10 < total.QuadPart});
        } else {
            out.push_back({label, L"--", 0, false});
        }
    }
    return out;
}

// ---------------- window ----------------

static const wchar_t kClass[] = L"OGD.RetroShell.Barra";
constexpr UINT WM_OGD_RELOAD = WM_APP + 1;
constexpr UINT_PTR kTimer = 1;
static HWND g_wnd, g_tray;
static HANDLE g_thread;
static HANDLE g_stop;   // set by Wh_ModUninit: every wait of the thread also watches it
static ULONG_PTR g_gdiplus;
static UINT g_taskbarCreated;

static bool LightTheme() {
    DWORD v = 0, size = sizeof(v);
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                 L"SystemUsesLightTheme", RRF_RT_REG_DWORD, nullptr, &v, &size);
    return v != 0;
}

// The taskbar of this explorer process (another explorer.exe may own it).
static HWND OwnTray() {
    HWND t = FindWindowW(L"Shell_TrayWnd", nullptr);
    DWORD pid = 0;
    if (t) GetWindowThreadProcessId(t, &pid);
    return pid == GetCurrentProcessId() ? t : nullptr;
}

static void Paint() {
    if (!g_wnd) return;
    if (!g_tray || !IsWindow(g_tray)) {
        g_tray = OwnTray();
        if (!g_tray) { ShowWindow(g_wnd, SW_HIDE); return; }
        SetWindowLongPtrW(g_wnd, GWLP_HWNDPARENT, (LONG_PTR)g_tray);   // owned: stays above the taskbar
    }
    AcquireSRWLockShared(&g_lock);
    Settings s = g_s;
    ReleaseSRWLockShared(&g_lock);

    RECT tb; GetWindowRect(g_tray, &tb);
    HMONITOR mon = MonitorFromWindow(g_tray, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{sizeof(mi)}; GetMonitorInfoW(mon, &mi);
    RECT vis; IntersectRect(&vis, &tb, &mi.rcMonitor);
    int tbH = tb.bottom - tb.top, tbW = tb.right - tb.left;
    // Auto-hidden or vertical taskbar: nothing to show.
    if (tbH <= 0 || tbW < tbH * 3 || (vis.bottom - vis.top) < tbH / 2) { ShowWindow(g_wnd, SW_HIDE); return; }

    auto items = Measure(s);
    if (items.empty()) { ShowWindow(g_wnd, SW_HIDE); return; }

    UINT dpi = GetDpiForWindow(g_tray); if (!dpi) dpi = 96;
    float k = dpi / 96.0f;
    auto px = [&](float v) { return v * k; };

    bool light = LightTheme();
    Color cText = light ? Color(255, 0x1D, 0x1A, 0x14) : Color(255, 0xF2, 0xEF, 0xE6);
    Color cLabel = light ? Color(255, 0x6A, 0x60, 0x50) : Color(255, 0xE8, 0xB8, 0x4A);
    Color cTrack = light ? Color(255, 0xD0, 0xD0, 0xD0) : Color(140, 0xE6, 0xE6, 0xE6);
    Color cBlue(255, 0x26, 0xA0, 0xDA), cRed(255, 0xDA, 0x26, 0x26);

    FontFamily fam(L"Segoe UI");
    Font fLabel(&fam, px(10), FontStyleBold, UnitPixel);
    Font fValue(&fam, px(12), FontStyleRegular, UnitPixel);

    // Widths, measured first.
    std::vector<float> widths;
    float gap = px(12), total = 0;
    {
        Bitmap scratch(1, 1, PixelFormat32bppPARGB);
        Graphics g(&scratch);
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        for (auto& it : items) {
            RectF a, b;
            g.MeasureString(it.label.c_str(), -1, &fLabel, PointF(0, 0), &a);
            g.MeasureString(it.value.c_str(), -1, &fValue, PointF(0, 0), &b);
            float w = std::max(a.Width + b.Width, px(46));
            widths.push_back(w);
            total += w;
        }
        total += gap * (items.size() - 1) + px(4);
    }
    int w = (int)total + 1, h = tbH;
    int m = (int)px((float)s.margin);
    int x = tb.left + m;
    if (s.nearTray) {
        HWND notify = FindWindowExW(g_tray, nullptr, L"TrayNotifyWnd", nullptr);
        RECT nr;
        if (notify && GetWindowRect(notify, &nr) && nr.right > nr.left) x = nr.left - m - w;
        else x = tb.right - (int)px(320) - m - w;   // no tray window: keep clear of the clock area
    }
    int y = tb.top;

    BITMAPINFO bi{}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB};
    void* bits = nullptr;
    HDC screen = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(screen);
    HBITMAP dib = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    HGDIOBJ old = SelectObject(mem, dib);
    {
        Bitmap surface(w, h, w * 4, PixelFormat32bppPARGB, (BYTE*)bits);
        Graphics g(&surface);
        // An almost invisible backdrop keeps the text crisp (ClearType needs an opaque-ish surface).
        g.Clear(Color(1, 0, 0, 0));
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        SolidBrush bText(cText), bLabel(cLabel), bTrack(cTrack), bBlue(cBlue), bRed(cRed);
        float cx = px(2);
        float textY = h / 2.0f - px(11), barY = h / 2.0f + px(6), barH = std::max(2.0f, px(3));
        for (size_t i = 0; i < items.size(); i++) {
            const auto& it = items[i];
            RectF a;
            g.MeasureString(it.label.c_str(), -1, &fLabel, PointF(0, 0), &a);
            g.DrawString(it.label.c_str(), -1, &fLabel, PointF(cx, textY + px(2)), &bLabel);
            g.DrawString(it.value.c_str(), -1, &fValue, PointF(cx + a.Width - px(2), textY), &bText);
            g.FillRectangle(&bTrack, cx, barY, widths[i], barH);
            g.FillRectangle(it.red ? &bRed : &bBlue, cx, barY, widths[i] * std::clamp(it.fill, 0.0f, 1.0f), barH);
            cx += widths[i] + gap;
        }
    }
    POINT pos{x, y}, src{0, 0}; SIZE size{w, h};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(g_wnd, screen, &pos, &size, mem, &src, 0, &blend, ULW_ALPHA);
    SelectObject(mem, old);
    DeleteObject(dib);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
    if (!IsWindowVisible(g_wnd)) ShowWindow(g_wnd, SW_SHOWNOACTIVATE);
}

static void Arm() {
    AcquireSRWLockShared(&g_lock);
    int sec = g_s.seconds;
    ReleaseSRWLockShared(&g_lock);
    SetTimer(g_wnd, kTimer, sec * 1000, nullptr);
}

static LRESULT CALLBACK WndProc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == g_taskbarCreated && g_taskbarCreated) { g_tray = nullptr; Paint(); return 0; }
    switch (msg) {
        case WM_TIMER:
            if (WaitForSingleObject(g_stop, 0) == WAIT_OBJECT_0) { DestroyWindow(w); return 0; }
            Paint();
            return 0;
        case WM_OGD_RELOAD: LoadSettings(); Arm(); Paint(); return 0;
        case WM_DISPLAYCHANGE: case WM_SETTINGCHANGE: case WM_DPICHANGED: Paint(); return 0;
        case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
        case WM_CLOSE: DestroyWindow(w); return 0;
        case WM_DESTROY: KillTimer(w, kTimer); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}

static HMODULE ThisModule() {
    HMODULE m = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       (LPCWSTR)&ThisModule, &m);
    return m;
}

static DWORD WINAPI UiThread(LPVOID) {
    // Only the explorer.exe that owns the taskbar shows the panel; wait for it at logon.
    for (int i = 0; i < 120 && !(g_tray = OwnTray()); i++) {
        if (FindWindowW(L"Shell_TrayWnd", nullptr)) return 0;   // the taskbar belongs to another explorer.exe
        if (WaitForSingleObject(g_stop, 500) == WAIT_OBJECT_0) return 0;
    }
    if (!g_tray) return 0;

    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    WNDCLASSW wc{}; wc.lpfnWndProc = WndProc; wc.hInstance = ThisModule(); wc.lpszClassName = kClass;
    RegisterClassW(&wc);
    g_taskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");
    g_wnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, kClass,
                            L"OGD Barra", WS_POPUP, 0, 0, 1, 1, g_tray, nullptr, wc.hInstance, nullptr);
    if (!g_wnd) { UnregisterClassW(kClass, wc.hInstance); return 1; }
    // Uninit may have run while the window was being created: it could not post WM_CLOSE to it.
    if (WaitForSingleObject(g_stop, 0) == WAIT_OBJECT_0) DestroyWindow(g_wnd);
    CpuPercent();   // baseline for the first reading
    Paint();
    Arm();
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    g_wnd = nullptr;
    UnregisterClassW(kClass, wc.hInstance);
    return 0;
}

BOOL Init() {
    LoadSettings();
    GdiplusStartupInput in;
    if (GdiplusStartup(&g_gdiplus, &in, nullptr) != Ok) return FALSE;
    g_stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    g_thread = g_stop ? CreateThread(nullptr, 0, UiThread, nullptr, 0, nullptr) : nullptr;
    return g_thread != nullptr;
}

void SettingsChanged() {
    if (g_wnd) PostMessageW(g_wnd, WM_OGD_RELOAD, 0, 0);
    else LoadSettings();
}

void Uninit() {
    if (g_stop) SetEvent(g_stop);
    if (g_wnd) PostMessageW(g_wnd, WM_CLOSE, 0, 0);
    if (g_thread) {
        // The thread must be gone before the DLL is unloaded: its code lives in this DLL.
        // WM_CLOSE ends it at once; if it was still creating the window, the next timer tick does.
        WaitForSingleObject(g_thread, INFINITE);
        CloseHandle(g_thread);
    }
    if (g_stop) CloseHandle(g_stop);
    GdiplusShutdown(g_gdiplus);
}
}  // namespace Barra

namespace Desktop {
// ---------------- settings ----------------

struct Settings {
    std::wstring position = L"altoDestra";
    int margin = 48;
    int scale = 100;
    std::wstring colors = L"ogd";
    bool seconds = false;
    bool date = true;
    bool cpu = true;
    bool ram = true;
    std::vector<wchar_t> drives;
};
static Settings g_s;
static SRWLOCK g_lock = SRWLOCK_INIT;

static void LoadSettings() {
    Settings s;
    PCWSTR v = Wh_GetStringSetting(L"desktop.posizione"); if (v && *v) s.position = v; Wh_FreeStringSetting(v);
    s.margin = std::clamp(Wh_GetIntSetting(L"desktop.margine"), 0, 2000);
    s.scale = std::clamp(Wh_GetIntSetting(L"desktop.scala"), 40, 400);
    v = Wh_GetStringSetting(L"desktop.colori"); if (v && *v) s.colors = v; Wh_FreeStringSetting(v);
    s.seconds = Wh_GetIntSetting(L"desktop.secondi") != 0;
    s.date = Wh_GetIntSetting(L"desktop.data") != 0;
    s.cpu = Wh_GetIntSetting(L"desktop.cpu") != 0;
    s.ram = Wh_GetIntSetting(L"desktop.ram") != 0;
    v = Wh_GetStringSetting(L"desktop.dischi");
    for (const wchar_t* p = v; p && *p; p++) {
        wchar_t c = towupper(*p);
        if (c >= L'A' && c <= L'Z' && std::find(s.drives.begin(), s.drives.end(), c) == s.drives.end()) s.drives.push_back(c);
    }
    Wh_FreeStringSetting(v);
    AcquireSRWLockExclusive(&g_lock);
    g_s = s;
    ReleaseSRWLockExclusive(&g_lock);
}

// ---------------- drawing ----------------

static const wchar_t kClass[] = L"OGD.RetroShell.Desktop";
constexpr UINT WM_OGD_RELOAD = WM_APP + 1;
constexpr UINT_PTR kTimer = 1;
static HWND g_wnd;
static HANDLE g_thread;
static HANDLE g_stop;   // set on uninit: every wait of the thread also watches it
static ULONG_PTR g_gdiplus;

struct DriveLine { wchar_t letter; double freeGb, totalGb; bool ok; };

static std::vector<DriveLine> MeasureDrives(const std::vector<wchar_t>& letters) {
    std::vector<DriveLine> out;
    for (wchar_t l : letters) {
        wchar_t root[] = {l, L':', L'\\', 0};
        ULARGE_INTEGER avail{}, total{}, freeAll{};
        DriveLine d{l, 0, 0, false};
        if (GetDiskFreeSpaceExW(root, &avail, &total, &freeAll) && total.QuadPart) {
            d.freeGb = avail.QuadPart / 1073741824.0;
            d.totalGb = total.QuadPart / 1073741824.0;
            d.ok = true;
        }
        out.push_back(d);
    }
    return out;
}

// CPU in use since the previous call (GetSystemTimes: kernel time includes idle).
static int CpuPercent() {
    static ULONGLONG lastIdle, lastTotal;
    FILETIME fi, fk, fu;
    if (!GetSystemTimes(&fi, &fk, &fu)) return -1;
    auto q = [](FILETIME f) { return ((ULONGLONG)f.dwHighDateTime << 32) | f.dwLowDateTime; };
    ULONGLONG idle = q(fi), total = q(fk) + q(fu);
    ULONGLONG dIdle = idle - lastIdle, dTotal = total - lastTotal;
    bool first = lastTotal == 0;
    lastIdle = idle; lastTotal = total;
    if (first || !dTotal) return -1;
    return (int)std::clamp<LONGLONG>((LONGLONG)(100 - dIdle * 100 / dTotal), 0, 100);
}

static std::wstring Now(bool seconds, bool withDate, std::wstring* dateOut) {
    SYSTEMTIME st; GetLocalTime(&st);
    wchar_t t[32];
    if (seconds) swprintf(t, 32, L"%02u:%02u:%02u", st.wHour, st.wMinute, st.wSecond);
    else swprintf(t, 32, L"%02u:%02u", st.wHour, st.wMinute);
    if (withDate) {
        wchar_t d[96] = L"";
        GetDateFormatEx(L"it-IT", 0, &st, L"dddd d MMMM yyyy", d, 96, nullptr);
        *dateOut = d;
    }
    return t;
}

static void Paint() {
    if (!g_wnd) return;
    AcquireSRWLockShared(&g_lock);
    Settings s = g_s;
    ReleaseSRWLockShared(&g_lock);

    UINT dpi = GetDpiForWindow(g_wnd); if (!dpi) dpi = 96;
    float k = dpi / 96.0f * s.scale / 100.0f;
    auto px = [&](float v) { return (int)(v * k + 0.5f); };

    std::wstring date;
    std::wstring time = Now(s.seconds, s.date, &date);
    auto drives = MeasureDrives(s.drives);
    std::wstring sys;
    if (s.cpu) {
        int c = CpuPercent();
        wchar_t t[32]; if (c >= 0) swprintf(t, 32, L"CPU %d%%", c); else swprintf(t, 32, L"CPU --");
        sys = t;
    }
    if (s.ram) {
        MEMORYSTATUSEX ms{sizeof(ms)};
        if (GlobalMemoryStatusEx(&ms)) {
            wchar_t t[64];
            swprintf(t, 64, L"RAM %lu%%  (%.1f di %.0f GB)", ms.dwMemoryLoad,
                     (ms.ullTotalPhys - ms.ullAvailPhys) / 1073741824.0, ms.ullTotalPhys / 1073741824.0);
            if (!sys.empty()) sys += L"     ";
            sys += t;
        }
    }

    Color cTime(255, 0xE8, 0xB8, 0x4A), cText(255, 0xF2, 0xEF, 0xE6), cShadow(150, 0, 0, 0);
    if (s.colors == L"chiaro") { cTime = Color(255, 255, 255, 255); cText = Color(235, 255, 255, 255); }
    else if (s.colors == L"scuro") { cTime = Color(255, 0x1D, 0x1A, 0x14); cText = Color(255, 0x3A, 0x36, 0x2E); cShadow = Color(90, 255, 255, 255); }

    FontFamily famTime(L"Segoe UI Variable Display"), famText(L"Segoe UI");
    FontFamily* ft = famTime.IsAvailable() ? &famTime : &famText;
    Font fTime(ft, (REAL)px(64), FontStyleRegular, UnitPixel);
    Font fDate(&famText, (REAL)px(18), FontStyleRegular, UnitPixel);
    Font fDrive(&famText, (REAL)px(14), FontStyleRegular, UnitPixel);

    // Size: measured on a scratch surface.
    int w = px(360), h = 0;
    {
        Bitmap scratch(1, 1, PixelFormat32bppPARGB);
        Graphics g(&scratch);
        RectF r;
        g.MeasureString(time.c_str(), -1, &fTime, PointF(0, 0), &r); w = std::max(w, (int)r.Width + px(16));
        h += (int)r.Height;
        if (s.date) {
            g.MeasureString(date.c_str(), -1, &fDate, PointF(0, 0), &r);
            w = std::max(w, (int)r.Width + px(16));
            h += (int)r.Height + px(2);
        }
        if (!sys.empty()) {
            g.MeasureString(sys.c_str(), -1, &fDrive, PointF(0, 0), &r);
            w = std::max(w, (int)r.Width + px(16));
            h += (int)r.Height + px(6);
        }
    }
    int rowH = px(34);
    h += px(10) + (int)drives.size() * rowH + px(8);

    // Position on the primary monitor's work area.
    HMONITOR mon = MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO mi{sizeof(mi)}; GetMonitorInfoW(mon, &mi);
    RECT wa = mi.rcWork; int m = px((float)s.margin);
    bool right = s.position == L"altoDestra" || s.position == L"bassoDestra";
    bool bottom = s.position == L"bassoDestra" || s.position == L"bassoSinistra";
    int x = right ? wa.right - m - w : wa.left + m, y = bottom ? wa.bottom - m - h : wa.top + m;
    if (s.position == L"centro") { x = (wa.left + wa.right - w) / 2; y = (wa.top + wa.bottom - h) / 2; }
    StringAlignment align = right ? StringAlignmentFar : (s.position == L"centro" ? StringAlignmentCenter : StringAlignmentNear);

    // Premultiplied 32-bit surface for UpdateLayeredWindow.
    BITMAPINFO bi{}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB};
    void* bits = nullptr;
    HDC screen = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(screen);
    HBITMAP dib = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    HGDIOBJ old = SelectObject(mem, dib);
    {
        Bitmap surface(w, h, w * 4, PixelFormat32bppPARGB, (BYTE*)bits);
        Graphics g(&surface);
        g.Clear(Color(0, 0, 0, 0));
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        StringFormat sf; sf.SetAlignment(align);
        SolidBrush bShadow(cShadow), bTime(cTime), bText(cText);
        float cy = 0;
        auto text = [&](const std::wstring& str, Font& f, SolidBrush& b) {
            RectF r(0, cy, (REAL)w, (REAL)h);
            RectF sh(r.X + px(1.5f), r.Y + px(1.5f), r.Width, r.Height);
            g.DrawString(str.c_str(), -1, &f, sh, &sf, &bShadow);
            g.DrawString(str.c_str(), -1, &f, r, &sf, &b);
            RectF m; g.MeasureString(str.c_str(), -1, &f, PointF(0, 0), &m);
            cy += m.Height;
        };
        text(time, fTime, bTime);
        if (s.date) { cy -= px(6); text(date, fDate, bText); }
        if (!sys.empty()) { cy += px(6); text(sys, fDrive, bText); }
        cy += px(10);
        int barW = px(220), barH = px(6);
        for (const auto& d : drives) {
            wchar_t line[96];
            if (d.ok) swprintf(line, 96, L"%c:   %.1f GB liberi su %.0f GB", d.letter, d.freeGb, d.totalGb);
            else swprintf(line, 96, L"%c:   non disponibile", d.letter);
            text(line, fDrive, bText);
            if (d.ok) {
                float bx = right ? w - barW : (s.position == L"centro" ? (w - barW) / 2.0f : 0);
                float used = (float)((d.totalGb - d.freeGb) / d.totalGb);
                bool red = d.freeGb * 10 < d.totalGb;   // same rule as the drive icons
                SolidBrush track(Color(200, 0xE6, 0xE6, 0xE6)), fill(red ? Color(255, 0xDA, 0x26, 0x26) : Color(255, 0x26, 0xA0, 0xDA));
                g.FillRectangle(&track, bx, cy + px(2), (REAL)barW, (REAL)barH);
                g.FillRectangle(&fill, bx, cy + px(2), barW * used, (REAL)barH);
                cy += barH + px(10);
            }
        }
    }
    POINT pos{x, y}, src{0, 0}; SIZE size{w, h};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(g_wnd, screen, &pos, &size, mem, &src, 0, &blend, ULW_ALPHA);
    SelectObject(mem, old);
    DeleteObject(dib);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
}

// ---------------- staying on the desktop ----------------

// The window right above the desktop (Progman/WorkerW with the icons): we sit just under every other window.
static HWND DesktopHost() {
    HWND progman = FindWindowW(L"Progman", nullptr);
    if (progman && FindWindowExW(progman, nullptr, L"SHELLDLL_DefView", nullptr)) return progman;
    HWND found = nullptr;
    EnumWindows([](HWND w, LPARAM p) -> BOOL {
        if (FindWindowExW(w, nullptr, L"SHELLDLL_DefView", nullptr)) { *(HWND*)p = w; return FALSE; }
        return TRUE;
    }, (LPARAM)&found);
    return found ? found : progman;
}

static HWND InsertAfter() {
    HWND host = DesktopHost();
    if (!host) return HWND_BOTTOM;
    for (HWND w = GetWindow(host, GW_HWNDPREV); w; w = GetWindow(w, GW_HWNDPREV)) {
        if (w == g_wnd || !IsWindowVisible(w)) continue;
        // 2.0.1.5: at sign-in, with no app open yet, the first one is the taskbar. Going after an always-on-top window
        // makes ours always-on-top too: the clock stayed over apps and games.
        if (GetWindowLongPtrW(w, GWL_EXSTYLE) & WS_EX_TOPMOST) break;
        return w;
    }
    return HWND_NOTOPMOST;   // nothing else open: just above the desktop
}

static void ScheduleTick() {
    AcquireSRWLockShared(&g_lock);
    bool sec = g_s.seconds;
    bool live = g_s.cpu || g_s.ram;   // CPU and RAM: every 2 seconds
    ReleaseSRWLockShared(&g_lock);
    SYSTEMTIME st; GetLocalTime(&st);
    UINT ms = sec ? 1000 - st.wMilliseconds : live ? 2000 - (st.wSecond % 2) * 1000 - st.wMilliseconds
                                                   : (60 - st.wSecond) * 1000 - st.wMilliseconds;
    SetTimer(g_wnd, kTimer, ms + 15, nullptr);
}

static LRESULT CALLBACK WndProc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_TIMER:
            if (WaitForSingleObject(g_stop, 0) == WAIT_OBJECT_0) { DestroyWindow(w); return 0; }
            // Whatever made it always-on-top, back to the desktop.
            if (GetWindowLongPtrW(w, GWL_EXSTYLE) & WS_EX_TOPMOST)
                SetWindowPos(w, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            Paint();
            ScheduleTick();
            return 0;
        case WM_OGD_RELOAD: LoadSettings(); Paint(); ScheduleTick(); return 0;
        case WM_DISPLAYCHANGE: case WM_DPICHANGED: case WM_SETTINGCHANGE: Paint(); return 0;
        case WM_WINDOWPOSCHANGING: {
            auto* p = (WINDOWPOS*)lp;
            if (!(p->flags & SWP_NOZORDER)) p->hwndInsertAfter = InsertAfter();
            return 0;
        }
        case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
        case WM_CLOSE: DestroyWindow(w); return 0;
        case WM_DESTROY: KillTimer(w, kTimer); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}

static HMODULE ThisModule() {
    HMODULE m = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       (LPCWSTR)&ThisModule, &m);
    return m;
}

// Inside explorer.exe (the single-file "OGD Completo" build) only the process that owns the taskbar
// draws the clock; in the tool process this is skipped.
static bool WaitForOwnShell() {
    if (!GetModuleHandleW(L"explorer.exe")) return true;
    for (int i = 0; i < 120; i++) {
        HWND t = FindWindowW(L"Shell_TrayWnd", nullptr);
        DWORD pid = 0;
        if (t) GetWindowThreadProcessId(t, &pid);
        if (t) return pid == GetCurrentProcessId();
        if (WaitForSingleObject(g_stop, 500) == WAIT_OBJECT_0) return false;
    }
    return false;
}

static DWORD WINAPI UiThread(LPVOID) {
    if (!WaitForOwnShell()) return 0;
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    WNDCLASSW wc{}; wc.lpfnWndProc = WndProc; wc.hInstance = ThisModule(); wc.lpszClassName = kClass;
    RegisterClassW(&wc);
    g_wnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, kClass, L"OGD Desktop",
                            WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, wc.hInstance, nullptr);
    if (!g_wnd) { UnregisterClassW(kClass, wc.hInstance); return 1; }
    // Uninit may have run while the window was being created: it could not post WM_CLOSE to it.
    if (WaitForSingleObject(g_stop, 0) == WAIT_OBJECT_0) DestroyWindow(g_wnd);
    Paint();
    SetWindowPos(g_wnd, InsertAfter(), 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    ScheduleTick();
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    g_wnd = nullptr;
    UnregisterClassW(kClass, wc.hInstance);
    return 0;
}

// ---------------- tool mod callbacks ----------------

BOOL Init() {
    LoadSettings();
    GdiplusStartupInput in;
    if (GdiplusStartup(&g_gdiplus, &in, nullptr) != Ok) return FALSE;
    g_stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    g_thread = g_stop ? CreateThread(nullptr, 0, UiThread, nullptr, 0, nullptr) : nullptr;
    return g_thread != nullptr;
}

void SettingsChanged() {
    if (g_wnd) PostMessageW(g_wnd, WM_OGD_RELOAD, 0, 0);
}

void Uninit() {
    if (g_stop) SetEvent(g_stop);
    if (g_wnd) PostMessageW(g_wnd, WM_CLOSE, 0, 0);
    if (g_thread) {
        // The thread must be gone before the DLL is unloaded: its code lives in this DLL.
        WaitForSingleObject(g_thread, INFINITE);
        CloseHandle(g_thread);
    }
    if (g_stop) CloseHandle(g_stop);
    GdiplusShutdown(g_gdiplus);
}
}  // namespace Desktop

namespace Volume {
static int g_step = 2;

static void LoadSettings() {
    g_step = std::clamp(Wh_GetIntSetting(L"volume.passo"), 1, 20);
}

// ---- disegno ----
// Same colours as the drive dial (OGD Dischi, "semaforo").
static Color LevelColor(int pct) {
    if (pct < 30) return Color(255, 0x3B, 0xAA, 0x4A);
    if (pct < 50) return Color(255, 0x26, 0xA0, 0xDA);
    if (pct < 65) return Color(255, 0xF0, 0xC4, 0x1B);
    if (pct < 80) return Color(255, 0xD9, 0x96, 0x00);
    if (pct <= 90) return Color(255, 0xE8, 0x5A, 0x24);
    return Color(255, 0xDA, 0x26, 0x26);
}

// 10 segments on 270 degrees (starting bottom left, clockwise) and a speaker in the middle.
static void DrawVolume(Graphics& g, float s, int pct, bool muted, bool lightBar) {
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    const int n = 10;
    const float start = 135.0f, span = 270.0f, step = span / n, gap = 7.0f;
    float th = std::max(2.0f, s * 0.17f);
    float r = s / 2.0f - th / 2.0f - s * 0.02f;
    Color off = lightBar ? Color(70, 0, 0, 0) : Color(90, 255, 255, 255);
    Color on = muted ? off : LevelColor(pct);
    int lit = muted ? 0 : (int)std::lround(pct * n / 100.0);
    if (!muted && pct > 0 && lit == 0) lit = 1;
    Pen penOn(on, th), penOff(off, th);
    RectF box(s / 2.0f - r, s / 2.0f - r, 2 * r, 2 * r);
    for (int i = 0; i < n; i++)
        g.DrawArc(i < lit ? &penOn : &penOff, box, start + i * step + gap / 2, step - gap);

    // Speaker glyph: muted, or 0-3 waves by level (Segoe Fluent Icons, Segoe MDL2 Assets as fallback).
    PCWSTR glyph = muted ? L"" : pct == 0 ? L"" : pct < 34 ? L"" : pct < 67 ? L"" : L"";
    FontFamily fluent(L"Segoe Fluent Icons"), mdl2(L"Segoe MDL2 Assets");
    FontFamily* fam = fluent.IsAvailable() ? &fluent : &mdl2;
    Font font(fam, s * 0.50f, FontStyleRegular, UnitPixel);
    StringFormat sf;
    sf.SetAlignment(StringAlignmentCenter);
    sf.SetLineAlignment(StringAlignmentCenter);
    SolidBrush ink(lightBar ? Color(255, 0x1A, 0x1A, 0x1A) : Color(255, 0xFF, 0xFF, 0xFF));
    g.DrawString(glyph, -1, &font, RectF(0, s * 0.02f, s, s), &sf, &ink);
}
// ---- fine disegno ----

// ---------------- audio ----------------

static const wchar_t kClass[] = L"OGD.RetroShell.Volume";
constexpr UINT WM_OGD_TRAY = WM_APP + 1;
constexpr UINT WM_OGD_UPDATE = WM_APP + 2;
constexpr UINT WM_OGD_REBIND = WM_APP + 3;
constexpr UINT WM_OGD_WHEEL = WM_APP + 4;
constexpr UINT WM_OGD_LEAVE = WM_APP + 5;
constexpr UINT WM_OGD_RELOAD = WM_APP + 6;
constexpr UINT kIconId = 1;

static HWND g_wnd;
static HANDLE g_thread;
static HANDLE g_stop;   // set on uninit: every wait of the thread also watches it
static ULONG_PTR g_gdiplus;
static IMMDeviceEnumerator* g_enum;
static IAudioEndpointVolume* g_vol;
static HICON g_icon;
static bool g_added;
static UINT g_taskbarCreated;
static HHOOK g_hook;
static RECT g_iconRect;

// Volume and device notifications come on audio threads: they only post to our window.
class VolumeCallback : public IAudioEndpointVolumeCallback {
public:
    ULONG STDMETHODCALLTYPE AddRef() override { return 1; }
    ULONG STDMETHODCALLTYPE Release() override { return 1; }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** out) override {
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IAudioEndpointVolumeCallback)) { *out = this; return S_OK; }
        *out = nullptr;
        return E_NOINTERFACE;
    }
    HRESULT STDMETHODCALLTYPE OnNotify(PAUDIO_VOLUME_NOTIFICATION_DATA) override {
        if (g_wnd) PostMessageW(g_wnd, WM_OGD_UPDATE, 0, 0);
        return S_OK;
    }
};

class DeviceCallback : public IMMNotificationClient {
public:
    ULONG STDMETHODCALLTYPE AddRef() override { return 1; }
    ULONG STDMETHODCALLTYPE Release() override { return 1; }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** out) override {
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IMMNotificationClient)) { *out = this; return S_OK; }
        *out = nullptr;
        return E_NOINTERFACE;
    }
    HRESULT STDMETHODCALLTYPE OnDefaultDeviceChanged(EDataFlow flow, ERole role, LPCWSTR) override {
        if (flow == eRender && role == eMultimedia && g_wnd) PostMessageW(g_wnd, WM_OGD_REBIND, 0, 0);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnDeviceStateChanged(LPCWSTR, DWORD) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnDeviceAdded(LPCWSTR) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnDeviceRemoved(LPCWSTR) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnPropertyValueChanged(LPCWSTR, const PROPERTYKEY) override { return S_OK; }
};

static VolumeCallback g_volumeCallback;
static DeviceCallback g_deviceCallback;

static void Unbind() {
    if (!g_vol) return;
    g_vol->UnregisterControlChangeNotify(&g_volumeCallback);
    g_vol->Release();
    g_vol = nullptr;
}

// The default playback device (it changes when speakers or headphones are switched).
static void Bind() {
    Unbind();
    IMMDevice* dev = nullptr;
    if (!g_enum || FAILED(g_enum->GetDefaultAudioEndpoint(eRender, eMultimedia, &dev))) return;
    if (SUCCEEDED(dev->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr, (void**)&g_vol)))
        g_vol->RegisterControlChangeNotify(&g_volumeCallback);
    dev->Release();
}

static bool ReadLevel(int* pct, bool* muted) {
    *pct = 0;
    *muted = true;
    if (!g_vol) return false;
    float v = 0;
    BOOL m = FALSE;
    if (FAILED(g_vol->GetMasterVolumeLevelScalar(&v)) || FAILED(g_vol->GetMute(&m))) return false;
    *pct = std::clamp((int)std::lround(v * 100), 0, 100);
    *muted = m != FALSE;
    return true;
}

// ---------------- icon ----------------

static bool LightTaskbar() {
    DWORD v = 0, size = sizeof(v);
    return RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                        L"SystemUsesLightTheme", RRF_RT_REG_DWORD, nullptr, &v, &size) == ERROR_SUCCESS && v != 0;
}

static HICON MakeIcon(int size, int pct, bool muted, bool lightBar) {
    Bitmap bmp(size, size, PixelFormat32bppARGB);
    {
        Graphics g(&bmp);
        g.Clear(Color(0, 0, 0, 0));
        DrawVolume(g, (float)size, pct, muted, lightBar);
    }
    HICON icon = nullptr;
    bmp.GetHICON(&icon);
    return icon;
}

static void UpdateIcon(bool add) {
    if (!g_wnd) return;
    int pct;
    bool muted;
    bool ok = ReadLevel(&pct, &muted);
    HWND tray = FindWindowW(L"Shell_TrayWnd", nullptr);
    UINT dpi = tray ? GetDpiForWindow(tray) : 96;
    if (!dpi) dpi = 96;
    // 27/12/2026: one and a half times the usual size; OGD Stile gives it that room in the taskbar (GrowVolume).
    HICON icon = MakeIcon(GetSystemMetricsForDpi(SM_CXSMICON, dpi) * 3 / 2, pct, muted, LightTaskbar());

    NOTIFYICONDATAW nid{};
    nid.cbSize = sizeof(nid);
    nid.hWnd = g_wnd;
    nid.uID = kIconId;
    nid.uFlags = NIF_ICON | NIF_TIP | NIF_MESSAGE | NIF_SHOWTIP;
    nid.uCallbackMessage = WM_OGD_TRAY;
    nid.hIcon = icon;
    if (!ok) swprintf(nid.szTip, ARRAYSIZE(nid.szTip), L"Volume: nessun dispositivo audio");
    else if (muted) swprintf(nid.szTip, ARRAYSIZE(nid.szTip), L"Volume %d%% (audio muto)", pct);
    else swprintf(nid.szTip, ARRAYSIZE(nid.szTip), L"Volume %d%%", pct);

    if (add || !g_added) {
        Shell_NotifyIconW(NIM_DELETE, &nid);   // a copy left by a previous load of the mod
        if (Shell_NotifyIconW(NIM_ADD, &nid)) {
            nid.uVersion = NOTIFYICON_VERSION_4;
            Shell_NotifyIconW(NIM_SETVERSION, &nid);
            g_added = true;
        }
    } else {
        Shell_NotifyIconW(NIM_MODIFY, &nid);
    }
    if (g_icon) DestroyIcon(g_icon);
    g_icon = icon;
}

static void RemoveIcon() {
    if (!g_added) return;
    NOTIFYICONDATAW nid{};
    nid.cbSize = sizeof(nid);
    nid.hWnd = g_wnd;
    nid.uID = kIconId;
    Shell_NotifyIconW(NIM_DELETE, &nid);
    g_added = false;
}

// ---------------- mouse wheel over the icon ----------------
// Notification icons get no wheel messages: while the mouse is over ours, a low-level mouse hook catches
// the wheel. It is set when the icon reports the mouse and removed as soon as the mouse leaves the icon.

static HMODULE ThisModule() {
    HMODULE m = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       (LPCWSTR)&ThisModule, &m);
    return m;
}

static LRESULT CALLBACK MouseHook(int code, WPARAM wp, LPARAM lp) {
    if (code == HC_ACTION) {
        auto* m = (MSLLHOOKSTRUCT*)lp;
        bool inside = PtInRect(&g_iconRect, m->pt) != FALSE;
        if (wp == WM_MOUSEWHEEL && inside) {
            PostMessageW(g_wnd, WM_OGD_WHEEL, (WPARAM)(SHORT)HIWORD(m->mouseData), 0);
            return 1;   // the wheel is ours: nothing under the icon scrolls
        }
        if (wp == WM_MOUSEMOVE && !inside) PostMessageW(g_wnd, WM_OGD_LEAVE, 0, 0);
    }
    return CallNextHookEx(nullptr, code, wp, lp);
}

static void StartHook() {
    NOTIFYICONIDENTIFIER id{};
    id.cbSize = sizeof(id);
    id.hWnd = g_wnd;
    id.uID = kIconId;
    if (FAILED(Shell_NotifyIconGetRect(&id, &g_iconRect))) return;
    if (!g_hook) g_hook = SetWindowsHookExW(WH_MOUSE_LL, MouseHook, ThisModule(), 0);
}

static void StopHook() {
    if (g_hook) UnhookWindowsHookEx(g_hook);
    g_hook = nullptr;
}

static void Wheel(int delta) {
    if (!g_vol) return;
    float v = 0;
    if (FAILED(g_vol->GetMasterVolumeLevelScalar(&v))) return;
    v = std::clamp(v + delta / (float)WHEEL_DELTA * g_step / 100.0f, 0.0f, 1.0f);
    v = std::round(v * 100.0f) / 100.0f;
    g_vol->SetMasterVolumeLevelScalar(v, nullptr);
    BOOL m = FALSE;
    if (delta > 0 && SUCCEEDED(g_vol->GetMute(&m)) && m) g_vol->SetMute(FALSE, nullptr);
}

static void ToggleMute() {
    BOOL m = FALSE;
    if (g_vol && SUCCEEDED(g_vol->GetMute(&m))) g_vol->SetMute(!m, nullptr);
}

// ---------------- menu ----------------
// 2.0.1.11: the classic sound window first, the page of the Settings app and the mixer one click away.
static void Open(PCWSTR file, PCWSTR args) { ShellExecuteW(nullptr, L"open", file, args, nullptr, SW_SHOWNORMAL); }

static void ShowMenu(POINT at) {
    static bool open;   // the menu runs its own message loop: a second right click must not start another
    if (open) return;
    HMENU m = CreatePopupMenu();
    if (!m) return;
    int pct;
    bool muted;
    bool ok = ReadLevel(&pct, &muted);
    bool it = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_ITALIAN;
    AppendMenuW(m, MF_STRING | (ok ? 0 : MF_GRAYED) | (ok && muted ? MF_CHECKED : 0), 1, it ? L"Audio muto" : L"Mute");
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING, 2, it ? L"Impostazioni audio classiche" : L"Classic sound settings");
    AppendMenuW(m, MF_STRING, 3, it ? L"Impostazioni audio moderne" : L"Modern sound settings");
    AppendMenuW(m, MF_STRING, 4, it ? L"Mixer volume" : L"Volume mixer");
    SetMenuDefaultItem(m, 2, FALSE);
    open = true;
    StopHook();
    SetForegroundWindow(g_wnd);   // otherwise a click elsewhere does not close it
    int cmd = TrackPopupMenuEx(m, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, at.x, at.y, g_wnd, nullptr);
    open = false;
    DestroyMenu(m);
    switch (cmd) {
        case 1: ToggleMute(); break;
        case 2: Open(L"control.exe", L"mmsys.cpl"); break;
        case 3: Open(L"ms-settings:sound", nullptr); break;
        case 4: Open(L"ms-settings:apps-volume", nullptr); break;
    }
}

// ---------------- window ----------------

static LRESULT CALLBACK WndProc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_OGD_TRAY:
            switch (LOWORD(lp)) {
                case WM_MOUSEMOVE: StartHook(); break;
                case NIN_SELECT: case NIN_KEYSELECT:
                    Open(L"ms-settings:apps-volume", nullptr);
                    break;
                case WM_CONTEXTMENU: ShowMenu({(short)LOWORD(wp), (short)HIWORD(wp)}); break;
                case WM_MBUTTONUP: ToggleMute(); break;
            }
            return 0;
        case WM_OGD_UPDATE: UpdateIcon(false); return 0;
        case WM_OGD_REBIND: Bind(); UpdateIcon(false); return 0;
        case WM_OGD_WHEEL: Wheel((int)(SHORT)wp); return 0;
        case WM_OGD_LEAVE: StopHook(); return 0;
        case WM_OGD_RELOAD: LoadSettings(); return 0;
        case WM_SETTINGCHANGE: case WM_DISPLAYCHANGE: UpdateIcon(false); return 0;   // light/dark taskbar, DPI
        case WM_CLOSE: DestroyWindow(w); return 0;
        case WM_DESTROY: StopHook(); RemoveIcon(); PostQuitMessage(0); return 0;
    }
    if (msg == g_taskbarCreated && g_taskbarCreated) {   // the taskbar was recreated: the icon must be added again
        g_added = false;
        UpdateIcon(true);
        return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}

// Only the explorer.exe that owns the taskbar shows the icon (other explorer windows may run in their own process).
static bool WaitForOwnShell() {
    for (int i = 0; i < 120; i++) {
        HWND t = FindWindowW(L"Shell_TrayWnd", nullptr);
        DWORD pid = 0;
        if (t) GetWindowThreadProcessId(t, &pid);
        if (t) return pid == GetCurrentProcessId();
        if (WaitForSingleObject(g_stop, 500) == WAIT_OBJECT_0) return false;
    }
    return false;
}

static DWORD WINAPI UiThread(LPVOID) {
    if (!WaitForOwnShell()) return 0;
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) return 1;
    if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator),
                                   (void**)&g_enum)))
        g_enum->RegisterEndpointNotificationCallback(&g_deviceCallback);
    g_taskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");

    WNDCLASSW wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = ThisModule();
    wc.lpszClassName = kClass;
    RegisterClassW(&wc);
    g_wnd = CreateWindowExW(WS_EX_TOOLWINDOW, kClass, L"OGD Volume", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr,
                            wc.hInstance, nullptr);
    if (g_wnd) {
        // Uninit may have run while the window was being created: it could not post WM_CLOSE to it.
        if (WaitForSingleObject(g_stop, 0) == WAIT_OBJECT_0) {
            DestroyWindow(g_wnd);
        } else {
            Bind();
            UpdateIcon(true);
        }
        MSG msg;
        while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    }
    g_wnd = nullptr;
    Unbind();
    if (g_enum) {
        g_enum->UnregisterEndpointNotificationCallback(&g_deviceCallback);
        g_enum->Release();
        g_enum = nullptr;
    }
    if (g_icon) DestroyIcon(g_icon);
    g_icon = nullptr;
    UnregisterClassW(kClass, wc.hInstance);
    CoUninitialize();
    return 0;
}

// ---------------- mod callbacks ----------------

BOOL Init() {
    LoadSettings();
    GdiplusStartupInput in;
    if (GdiplusStartup(&g_gdiplus, &in, nullptr) != Ok) return FALSE;
    g_stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    g_thread = g_stop ? CreateThread(nullptr, 0, UiThread, nullptr, 0, nullptr) : nullptr;
    return g_thread != nullptr;
}

void SettingsChanged() {
    if (g_wnd) PostMessageW(g_wnd, WM_OGD_RELOAD, 0, 0);
}

void Uninit() {
    if (g_stop) SetEvent(g_stop);
    if (g_wnd) PostMessageW(g_wnd, WM_CLOSE, 0, 0);
    if (g_thread) {
        // The thread must be gone before the DLL is unloaded: its code lives in this DLL.
        WaitForSingleObject(g_thread, INFINITE);
        CloseHandle(g_thread);
    }
    if (g_stop) CloseHandle(g_stop);
    GdiplusShutdown(g_gdiplus);
}
}  // namespace Volume

namespace Stile {
#undef GetCurrentTime   // winbase.h macro that breaks the XAML headers




// ---------------- the theme (same block in ogd-stile and ogd-menu) ----------------
// The choice lives in HKCU\Software\OGD\RetroShell\Skin, value "Skin": the app and OGD Start write it, the mod
// listens to it and changes look at once, with no recompile and no administrator rights.

enum Theme { kWin10, kWin8, kWin7, kWinXp };

static constexpr wchar_t kThemeKey[] = L"Software\\OGD\\RetroShell\\Skin";
static constexpr wchar_t kThemeSetting[] = L"tema";   // in the single file this setting belongs to no group

static Theme ReadTheme() {
    static const wchar_t* const ids[] = {L"win10", L"win8", L"win7", L"winxp"};
    PCWSTR set = Wh_GetStringSetting(kThemeSetting);
    wchar_t id[16] = {};
    if (set && *set && wcscmp(set, L"app") != 0) {
        wcsncpy(id, set, 15);
    } else {
        DWORD size = sizeof(id);
        if (RegGetValueW(HKEY_CURRENT_USER, kThemeKey, L"Skin", RRF_RT_REG_SZ, nullptr, id, &size) != ERROR_SUCCESS) id[0] = 0;
    }
    Wh_FreeStringSetting(set);
    for (int i = 0; i < 4; i++)
        if (_wcsicmp(id, ids[i]) == 0) return (Theme)i;
    return kWin10;
}

static Theme g_theme;
static HANDLE g_themeStop, g_themeThread;
static void OnThemeChanged();

static DWORD WINAPI ThemeThread(LPVOID) {
    HKEY key;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, kThemeKey, 0, nullptr, 0, KEY_NOTIFY | KEY_QUERY_VALUE, nullptr, &key, nullptr) != ERROR_SUCCESS)
        return 0;
    HANDLE changed = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    HANDLE waits[] = {g_themeStop, changed};
    while (changed && RegNotifyChangeKeyValue(key, FALSE, REG_NOTIFY_CHANGE_LAST_SET, changed, TRUE) == ERROR_SUCCESS) {
        // Asked for the notification first, then read: a change in between is never lost.
        Theme now = ReadTheme();
        if (now != g_theme) {
            g_theme = now;
            OnThemeChanged();
        }
        if (WaitForMultipleObjects(2, waits, FALSE, INFINITE) != WAIT_OBJECT_0 + 1) break;
    }
    if (changed) CloseHandle(changed);
    RegCloseKey(key);
    return 0;
}

static void StartThemeWatch() {
    g_themeStop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    g_themeThread = g_themeStop ? CreateThread(nullptr, 0, ThemeThread, nullptr, 0, nullptr) : nullptr;
}

static void StopThemeWatch() {
    if (g_themeStop) SetEvent(g_themeStop);
    if (g_themeThread) {
        WaitForSingleObject(g_themeThread, INFINITE);
        CloseHandle(g_themeThread);
    }
    if (g_themeStop) CloseHandle(g_themeStop);
    g_themeStop = g_themeThread = nullptr;
}

// ---------------- stili #OGD ----------------
// target: a chain of "Type#Name" joined by " > " (each one the direct parent of the next). A short type
// ("Grid") matches the full one ("Windows.UI.Xaml.Controls.Grid"). styles: "Property=Value; ...".
// $fondo and $bordo are the colours of the chosen variant (Windows 10). A brush is one colour or a vertical
// gradient: "grad #RRGGBB@0 #RRGGBB@0.5 #RRGGBB@1".

struct StyleRule {
    const wchar_t* target;
    const wchar_t* styles;
};

#define OGD_BAR L"Taskbar.TaskbarFrame > Grid#RootGrid > Taskbar.TaskbarBackground > Grid > Rectangle#BackgroundFill"
#define OGD_START L"ExperienceToggleButton#LaunchListButton > TaskListButtonPanel#ExperienceToggleButtonRootPanel > Border#BackgroundElement"

// Windows 10: flat and square. The highlight of the buttons fills the button, the line under open apps is thin and
// as wide as the button (names read from the tree of build 26300 with the "albero" option).
static const StyleRule kRulesWin10[] = {
    {OGD_BAR, L"Fill=$fondo"},
    {L"Rectangle#BackgroundStroke", L"Fill=$bordo"},
    {L"MenuFlyoutPresenter", L"CornerRadius=0"},
    {L"ToolTip > ContentPresenter#LayoutRoot", L"CornerRadius=0"},
    {L"Grid#IconPanel > Border#BackgroundElement", L"CornerRadius=0; Margin=0"},
    {L"Border#BackgroundBorder", L"CornerRadius=0"},
    {L"Rectangle#RunningIndicator", L"RadiusX=0; RadiusY=0; Height=2; MinWidth=38; VerticalAlignment=Bottom"},
};

// Windows 8: one full colour, square, white line.
static const StyleRule kRulesWin8[] = {
    {OGD_BAR, L"Fill=#2B867D"},
    {L"Rectangle#BackgroundStroke", L"Fill=#2B867D"},
    {L"MenuFlyoutPresenter", L"CornerRadius=0"},
    {L"ToolTip > ContentPresenter#LayoutRoot", L"CornerRadius=0"},
    {L"Grid#IconPanel > Border#BackgroundElement", L"CornerRadius=0; Margin=0"},
    {L"Border#BackgroundBorder", L"CornerRadius=0"},
    {OGD_START, L"CornerRadius=0; Margin=0; Background=#0A4A45"},
    {L"Rectangle#RunningIndicator", L"RadiusX=0; RadiusY=0; Height=3; MinWidth=38; VerticalAlignment=Bottom; Fill=#E8FFFC"},
    {L"TextBlock#TimeInnerTextBlock", L"Foreground=#FFFFFF"},
    {L"TextBlock#DateInnerTextBlock", L"Foreground=#FFFFFF"},
    {L"TextBlock#InnerTextBlock", L"Foreground=#FFFFFF"},
    {L"TextBlock#LabelControl", L"Foreground=#FFFFFF"},
};

// Windows 7: a glass look drawn with a gradient (light on top, dark in the middle), round Start button.
static const StyleRule kRulesWin7[] = {
    {OGD_BAR, L"Fill=grad #5B89B0@0 #2F5F86@0.45 #1F4666@0.5 #173650@1"},
    {L"Rectangle#BackgroundStroke", L"Fill=#8FB6D6"},
    {L"MenuFlyoutPresenter", L"CornerRadius=4"},
    {L"ToolTip > ContentPresenter#LayoutRoot", L"CornerRadius=3"},
    {L"Grid#IconPanel > Border#BackgroundElement", L"CornerRadius=3; Margin=1,2"},
    {L"Border#BackgroundBorder", L"CornerRadius=3"},
    {OGD_START, L"CornerRadius=20; Width=40; Height=40; HorizontalAlignment=Center; VerticalAlignment=Center; "
                L"BorderThickness=1; BorderBrush=#B9D6EE; Background=grad #7FB2DC@0 #2C6EA6@0.5 #14507F@0.52 #3C8CC8@1"},
    {L"Rectangle#RunningIndicator", L"RadiusX=1; RadiusY=1; Height=3; MinWidth=34; VerticalAlignment=Bottom; Fill=#BFE4FF"},
    {L"TextBlock#TimeInnerTextBlock", L"Foreground=#FFFFFF"},
    {L"TextBlock#DateInnerTextBlock", L"Foreground=#FFFFFF"},
    {L"TextBlock#InnerTextBlock", L"Foreground=#FFFFFF"},
    {L"TextBlock#LabelControl", L"Foreground=#FFFFFF"},
};

// Windows XP: blue bar, green Start button rounded on the right, light blue clock area.
static const StyleRule kRulesWinXp[] = {
    {OGD_BAR, L"Fill=grad #4A86F0@0 #2F66DA@0.12 #2A5FD4@0.85 #1F50C8@1"},
    {L"Rectangle#BackgroundStroke", L"Fill=#7FAAF7"},
    {L"MenuFlyoutPresenter", L"CornerRadius=0"},
    {L"ToolTip > ContentPresenter#LayoutRoot", L"CornerRadius=0"},
    {L"Grid#IconPanel > Border#BackgroundElement", L"CornerRadius=3; Margin=1,4"},
    {L"Border#BackgroundBorder", L"CornerRadius=3"},
    {OGD_START, L"CornerRadius=0,14,14,0; Margin=0; Background=grad #6CC26C@0 #3C9A3C@0.2 #3C9A3C@0.8 #2A7A2A@1"},
    {L"#SystemTrayFrameGrid", L"Background=grad #4FB4F2@0 #1A8FE0@0.15 #1A8FE0@0.85 #1278C4@1"},
    {L"Rectangle#RunningIndicator", L"RadiusX=1; RadiusY=1; Height=3; MinWidth=34; VerticalAlignment=Bottom; Fill=#CFE0F7"},
    {L"TextBlock#TimeInnerTextBlock", L"Foreground=#FFFFFF"},
    {L"TextBlock#DateInnerTextBlock", L"Foreground=#FFFFFF"},
    {L"TextBlock#InnerTextBlock", L"Foreground=#FFFFFF"},
    {L"TextBlock#LabelControl", L"Foreground=#FFFFFF"},
};

struct RuleTable {
    const StyleRule* rules;
    size_t count;
};

// In the order of Theme.
static const RuleTable kThemeRules[] = {
    {kRulesWin10, std::size(kRulesWin10)},
    {kRulesWin8, std::size(kRulesWin8)},
    {kRulesWin7, std::size(kRulesWin7)},
    {kRulesWinXp, std::size(kRulesWinXp)},
};

// New elements, added next to the target (in the same panel). $logo is the colour of the variant.
struct InsertRule {
    const wchar_t* target;
    const wchar_t* name;     // x:Name of the new element: it is never added twice
    const wchar_t* markup;
};

// 2.0.1.6: the Start button keeps the logo Windows draws; the #OGD logo moved to "Proprietà del computer" in OGD Start.
static const std::vector<InsertRule> kInserts = {};

struct Variant {
    const wchar_t* id;
    const wchar_t* fondo;
    const wchar_t* bordo;
    const wchar_t* logo;
};

static const Variant kVariants[] = {
    {L"scuro", L"#121218", L"#2A2A36", L"#FFFFFF"},
    {L"chiaro", L"#EBE6DA", L"#D9D2C2", L"#1A1A1A"},
    {L"ogd", L"#0B0B0F", L"#E8B84A", L"#E8B84A"},
};

// ---------------- rules, parsed ----------------

namespace wf = winrt::Windows::Foundation;
namespace wux = winrt::Windows::UI::Xaml;

struct Segment {
    std::wstring type, name;
};

struct Setter {
    std::wstring prop, value;
};

struct Rule {
    std::vector<Segment> chain;
    std::vector<Setter> setters;
};


struct Insert {
    std::vector<Segment> chain;
    std::wstring name, markup;
};

// The parsed rules of the theme in use. Replaced as a whole when the theme changes: whoever is using the old set keeps
// it alive until done.
struct RuleSet {
    std::vector<Rule> rules;
    std::vector<Insert> inserts;
};

static std::shared_ptr<const RuleSet> g_set;            // under g_treeLock
static std::vector<std::vector<Segment>> g_allChains;   // targets of every theme: the elements worth remembering
static bool g_dumpTree;
static bool g_startOgd;

static std::wstring Trim(std::wstring s) {
    size_t a = s.find_first_not_of(L" \t"), b = s.find_last_not_of(L" \t");
    return a == std::wstring::npos ? std::wstring() : s.substr(a, b - a + 1);
}

static std::vector<std::wstring> Split(const std::wstring& s, const std::wstring& sep) {
    std::vector<std::wstring> out;
    size_t pos = 0;
    for (;;) {
        size_t next = s.find(sep, pos);
        out.push_back(Trim(s.substr(pos, next == std::wstring::npos ? std::wstring::npos : next - pos)));
        if (next == std::wstring::npos) break;
        pos = next + sep.size();
    }
    return out;
}

static std::wstring Expand(std::wstring v, const Variant& var) {
    struct { const wchar_t* key; const wchar_t* val; } tokens[] = {{L"$fondo", var.fondo}, {L"$bordo", var.bordo}, {L"$logo", var.logo}};
    for (auto& t : tokens)
        for (size_t p; (p = v.find(t.key)) != std::wstring::npos;) v.replace(p, wcslen(t.key), t.val);
    return v;
}

static std::vector<Segment> ParseChain(const wchar_t* target) {
    std::vector<Segment> chain;
    for (auto& seg : Split(target, L">")) {
        size_t hash = seg.find(L'#');
        chain.push_back(hash == std::wstring::npos ? Segment{seg, L""}
                                                   : Segment{seg.substr(0, hash), seg.substr(hash + 1)});
    }
    return chain;
}

static std::shared_ptr<const RuleSet> BuildRules(Theme theme) {
    PCWSTR id = Wh_GetStringSetting(L"stile.variante");
    const Variant* var = &kVariants[0];
    for (auto& v : kVariants)
        if (id && wcscmp(id, v.id) == 0) var = &v;
    Wh_FreeStringSetting(id);

    auto set = std::make_shared<RuleSet>();
    for (auto& ins : kInserts) set->inserts.push_back({ParseChain(ins.target), ins.name, Expand(ins.markup, *var)});
    const RuleTable& table = kThemeRules[theme];
    for (size_t i = 0; i < table.count; i++) {
        Rule rule;
        rule.chain = ParseChain(table.rules[i].target);
        for (auto& st : Split(table.rules[i].styles, L";")) {
            size_t eq = st.find(L'=');
            if (eq != std::wstring::npos)
                rule.setters.push_back({Trim(st.substr(0, eq)), Expand(Trim(st.substr(eq + 1)), *var)});
        }
        set->rules.push_back(std::move(rule));
    }
    return set;
}

static void LoadSettings() {
    g_dumpTree = Wh_GetIntSetting(L"stile.albero") != 0;
    g_startOgd = Wh_GetIntSetting(L"stile.startOgd") != 0;
    g_theme = ReadTheme();
    g_set = BuildRules(g_theme);
    g_allChains.clear();
    for (auto& table : kThemeRules)
        for (size_t i = 0; i < table.count; i++) g_allChains.push_back(ParseChain(table.rules[i].target));
}

// ---------------- the tree the engine has seen ----------------

struct Node {
    InstanceHandle parent;
    std::wstring type, name;
};

static std::mutex g_treeLock;
static std::unordered_map<InstanceHandle, Node> g_tree;

static bool TypeMatches(const std::wstring& want, const std::wstring& full) {
    if (want.empty() || want == full) return true;
    return full.size() > want.size() && full[full.size() - want.size() - 1] == L'.' &&
           full.compare(full.size() - want.size(), want.size(), want) == 0;
}

static bool SegmentMatches(const Segment& s, const Node& n) {
    return TypeMatches(s.type, n.type) && (s.name.empty() || s.name == n.name);
}

// Called with g_treeLock held: the last segment is the element, each earlier one its direct parent.
static bool ChainMatches(const std::vector<Segment>& chain, InstanceHandle handle) {
    InstanceHandle h = handle;
    for (size_t i = chain.size(); i-- > 0;) {
        auto it = g_tree.find(h);
        if (it == g_tree.end() || !SegmentMatches(chain[i], it->second)) return false;
        h = it->second.parent;
    }
    return true;
}

static bool RuleMatches(const Rule& r, InstanceHandle handle) { return ChainMatches(r.chain, handle); }

// ---------------- properties ----------------

enum class Kind { Brush, Corner, Thickness, Number, Visibility, HAlign, VAlign };

static wux::DependencyProperty FindProperty(const wux::DependencyObject& o, const std::wstring& p, Kind& k) {
    using namespace wux::Controls;
    namespace sh = wux::Shapes;
    if (p == L"Fill" || p == L"Stroke") {
        k = Kind::Brush;
        if (o.try_as<sh::Shape>()) return p == L"Fill" ? sh::Shape::FillProperty() : sh::Shape::StrokeProperty();
        return nullptr;
    }
    if (p == L"Background" || p == L"BorderBrush" || p == L"Foreground") {
        k = Kind::Brush;
        bool bg = p == L"Background", bb = p == L"BorderBrush";
        if (o.try_as<Control>())
            return bg ? Control::BackgroundProperty() : bb ? Control::BorderBrushProperty() : Control::ForegroundProperty();
        if (o.try_as<ContentPresenter>())
            return bg ? ContentPresenter::BackgroundProperty()
                      : bb ? ContentPresenter::BorderBrushProperty() : ContentPresenter::ForegroundProperty();
        if (!bg && !bb && o.try_as<TextBlock>()) return TextBlock::ForegroundProperty();
        if (o.try_as<Border>()) return bg ? Border::BackgroundProperty() : bb ? Border::BorderBrushProperty() : nullptr;
        if (o.try_as<Grid>()) return bg ? Panel::BackgroundProperty() : bb ? Grid::BorderBrushProperty() : nullptr;
        if (bg && o.try_as<Panel>()) return Panel::BackgroundProperty();
        return nullptr;
    }
    if (p == L"CornerRadius" || p == L"BorderThickness" || p == L"Padding") {
        bool cr = p == L"CornerRadius", bt = p == L"BorderThickness";
        k = cr ? Kind::Corner : Kind::Thickness;
        if (o.try_as<Control>())
            return cr ? Control::CornerRadiusProperty() : bt ? Control::BorderThicknessProperty() : Control::PaddingProperty();
        if (o.try_as<ContentPresenter>())
            return cr ? ContentPresenter::CornerRadiusProperty()
                      : bt ? ContentPresenter::BorderThicknessProperty() : ContentPresenter::PaddingProperty();
        if (o.try_as<Border>())
            return cr ? Border::CornerRadiusProperty() : bt ? Border::BorderThicknessProperty() : Border::PaddingProperty();
        if (o.try_as<Grid>())
            return cr ? Grid::CornerRadiusProperty() : bt ? Grid::BorderThicknessProperty() : Grid::PaddingProperty();
        if (!cr && !bt && o.try_as<TextBlock>()) return TextBlock::PaddingProperty();
        return nullptr;
    }
    if (p == L"Margin") { k = Kind::Thickness; return wux::FrameworkElement::MarginProperty(); }
    if (p == L"Width") { k = Kind::Number; return wux::FrameworkElement::WidthProperty(); }
    if (p == L"Height") { k = Kind::Number; return wux::FrameworkElement::HeightProperty(); }
    if (p == L"MinWidth") { k = Kind::Number; return wux::FrameworkElement::MinWidthProperty(); }
    if (p == L"MinHeight") { k = Kind::Number; return wux::FrameworkElement::MinHeightProperty(); }
    if (p == L"MaxWidth") { k = Kind::Number; return wux::FrameworkElement::MaxWidthProperty(); }
    if (p == L"Opacity") { k = Kind::Number; return wux::UIElement::OpacityProperty(); }
    if (p == L"Visibility") { k = Kind::Visibility; return wux::UIElement::VisibilityProperty(); }
    if (p == L"HorizontalAlignment") { k = Kind::HAlign; return wux::FrameworkElement::HorizontalAlignmentProperty(); }
    if (p == L"VerticalAlignment") { k = Kind::VAlign; return wux::FrameworkElement::VerticalAlignmentProperty(); }
    if (p == L"RadiusX" || p == L"RadiusY") {
        k = Kind::Number;
        if (o.try_as<sh::Rectangle>()) return p == L"RadiusX" ? sh::Rectangle::RadiusXProperty() : sh::Rectangle::RadiusYProperty();
        return nullptr;
    }
    if (p == L"FontSize") {
        k = Kind::Number;
        if (o.try_as<Control>()) return Control::FontSizeProperty();
        if (o.try_as<TextBlock>()) return TextBlock::FontSizeProperty();
        return nullptr;
    }
    return nullptr;
}

static std::vector<double> Numbers(const std::wstring& v) {
    std::vector<double> out;
    for (auto& part : Split(v, L",")) out.push_back(_wtof(part.c_str()));
    return out;
}

// #RRGGBB or #AARRGGBB.
static bool ParseColor(const std::wstring& v, winrt::Windows::UI::Color& c) {
    if ((v.size() != 7 && v.size() != 9) || v[0] != L'#') return false;
    unsigned long x = wcstoul(v.c_str() + 1, nullptr, 16);
    c.A = v.size() == 9 ? (uint8_t)(x >> 24) : 255;
    c.R = (uint8_t)(x >> 16);
    c.G = (uint8_t)(x >> 8);
    c.B = (uint8_t)x;
    return true;
}

static wf::IInspectable MakeValue(Kind k, const std::wstring& v) {
    switch (k) {
        case Kind::Brush: {
            winrt::Windows::UI::Color c{0, 0, 0, 0};
            if (v.rfind(L"grad ", 0) == 0) {
                wux::Media::LinearGradientBrush brush;
                brush.StartPoint({0, 0});
                brush.EndPoint({0, 1});
                for (auto& part : Split(v.substr(5), L" ")) {
                    size_t at = part.find(L'@');
                    if (at == std::wstring::npos || !ParseColor(part.substr(0, at), c)) return nullptr;
                    wux::Media::GradientStop stop;
                    stop.Color(c);
                    stop.Offset(_wtof(part.c_str() + at + 1));
                    brush.GradientStops().Append(stop);
                }
                return brush;
            }
            if (v != L"Transparent" && !ParseColor(v, c)) return nullptr;
            return wux::Media::SolidColorBrush(c);
        }
        case Kind::Corner: {
            auto n = Numbers(v);
            if (n.size() == 1) return winrt::box_value(wux::CornerRadius{n[0], n[0], n[0], n[0]});
            if (n.size() == 4) return winrt::box_value(wux::CornerRadius{n[0], n[1], n[2], n[3]});
            return nullptr;
        }
        case Kind::Thickness: {
            auto n = Numbers(v);
            if (n.size() == 1) return winrt::box_value(wux::Thickness{n[0], n[0], n[0], n[0]});
            if (n.size() == 2) return winrt::box_value(wux::Thickness{n[0], n[1], n[0], n[1]});
            if (n.size() == 4) return winrt::box_value(wux::Thickness{n[0], n[1], n[2], n[3]});
            return nullptr;
        }
        case Kind::Number: return winrt::box_value(_wtof(v.c_str()));
        case Kind::Visibility:
            return winrt::box_value(v == L"Collapsed" ? wux::Visibility::Collapsed : wux::Visibility::Visible);
        case Kind::HAlign:
            return winrt::box_value(v == L"Left" ? wux::HorizontalAlignment::Left
                                    : v == L"Right" ? wux::HorizontalAlignment::Right
                                    : v == L"Center" ? wux::HorizontalAlignment::Center
                                                     : wux::HorizontalAlignment::Stretch);
        case Kind::VAlign:
            return winrt::box_value(v == L"Top" ? wux::VerticalAlignment::Top
                                    : v == L"Bottom" ? wux::VerticalAlignment::Bottom
                                    : v == L"Center" ? wux::VerticalAlignment::Center
                                                     : wux::VerticalAlignment::Stretch);
    }
    return nullptr;
}

// Every value we set, with the one it replaced: Uninit puts them back.
struct Applied {
    winrt::weak_ref<wux::DependencyObject> element;
    wux::DependencyProperty property{nullptr};
    wf::IInspectable previous;
    winrt::Windows::UI::Core::CoreDispatcher dispatcher{nullptr};
};

static std::mutex g_appliedLock;
// False once the mod is stopping: a job that a busy taskbar runs late must not style anything, nor call Windhawk.
static std::atomic<bool> g_live{false};
static int g_appliedCount;
static std::vector<Applied> g_applied;

// Menus, tooltips and closed taskbar buttons are gone for good: their values are dropped, or the list grows for as long as
// explorer.exe runs. The dropped ones are destroyed after the lock is released. Called when the list has doubled.
static size_t g_appliedSweep = 512;   // under g_appliedLock
static void SweepApplied() {
    std::vector<Applied> gone;
    std::vector<wux::DependencyObject> held;   // if ours is the last reference, the element must not die inside the lock
    std::lock_guard<std::mutex> lock(g_appliedLock);
    if (g_applied.size() < g_appliedSweep) return;
    auto alive = std::stable_partition(g_applied.begin(), g_applied.end(), [&held](const Applied& a) {
        try {
            if (!a.dispatcher || !a.dispatcher.HasThreadAccess()) return true;   // of another thread: its own turn
            auto o = a.element.get();
            if (!o) return false;
            held.push_back(std::move(o));
        } catch (...) {
        }
        return true;
    });
    gone.assign(std::make_move_iterator(alive), std::make_move_iterator(g_applied.end()));
    g_applied.erase(alive, g_applied.end());
    g_appliedSweep = std::max<size_t>(512, g_applied.size() * 2);
}

static void ApplySetters(const wux::DependencyObject& o, const Rule& r) {
    SweepApplied();
    for (auto& s : r.setters) {
        Kind k;
        wux::DependencyProperty dp{nullptr};
        try {
            dp = FindProperty(o, s.prop, k);
        } catch (...) {
        }
        if (!dp) {
            Wh_Log(L"proprieta %s non supportata qui", s.prop.c_str());
            continue;
        }
        try {
            auto value = MakeValue(k, s.value);
            if (!value) { Wh_Log(L"valore non valido: %s=%s", s.prop.c_str(), s.value.c_str()); continue; }
            Applied a;
            a.element = winrt::make_weak(o);
            a.property = dp;
            a.previous = o.ReadLocalValue(dp);
            a.dispatcher = o.Dispatcher();
            o.SetValue(dp, value);
            std::lock_guard<std::mutex> lock(g_appliedLock);
            g_applied.push_back(std::move(a));
            g_appliedCount++;
        } catch (winrt::hresult_error const& e) {
            Wh_Log(L"%s non impostata: %08X", s.prop.c_str(), (unsigned)e.code());
        } catch (...) {
        }
    }
}

// Elements we added: Uninit takes them out again.
struct Added {
    winrt::weak_ref<wux::Controls::Panel> panel;
    wux::UIElement element{nullptr};
    winrt::Windows::UI::Core::CoreDispatcher dispatcher{nullptr};
};

static std::vector<Added> g_added;   // under g_appliedLock

static void InsertNextTo(const wux::DependencyObject& target, const Insert& ins) {
    try {
        auto panel = wux::Media::VisualTreeHelper::GetParent(target).try_as<wux::Controls::Panel>();
        if (!panel) { Wh_Log(L"%s: il genitore non e un pannello", ins.name.c_str()); return; }
        for (auto const& child : panel.Children()) {
            auto fe = child.try_as<wux::FrameworkElement>();
            if (fe && fe.Name() == ins.name) return;   // already there
        }
        auto element = wux::Markup::XamlReader::Load(ins.markup).as<wux::UIElement>();
        panel.Children().Append(element);
        std::lock_guard<std::mutex> lock(g_appliedLock);
        g_added.push_back({winrt::make_weak(panel), element, panel.Dispatcher()});
        g_appliedCount++;
    } catch (winrt::hresult_error const& e) {
        Wh_Log(L"%s non aggiunto: %08X", ins.name.c_str(), (unsigned)e.code());
    } catch (...) {
    }
}

static void RemoveAdded() {
    std::vector<Added> list;
    {
        std::lock_guard<std::mutex> lock(g_appliedLock);
        list.swap(g_added);
    }
    for (auto& a : list) {
        if (!a.dispatcher) continue;
        std::shared_ptr<void> done(CreateEventW(nullptr, TRUE, FALSE, nullptr), CloseHandle);
        try {
            a.dispatcher.RunAsync(winrt::Windows::UI::Core::CoreDispatcherPriority::Normal, [a, done] {
                try {
                    if (auto panel = a.panel.get()) {
                        uint32_t i;
                        if (panel.Children().IndexOf(a.element, i)) panel.Children().RemoveAt(i);
                    }
                } catch (...) {
                }
                SetEvent(done.get());
            });
            WaitForSingleObject(done.get(), 5000);
        } catch (...) {
        }
    }
}

// ---- the #OGD volume icon, larger ---------------------------------------------------------------------
// The taskbar draws every notification icon 16 pixels wide, whatever the picture: too small for a dial with a speaker
// inside. Only ours (OGD Volume, recognised by its tooltip) becomes 24; its place in the taskbar is already 32 wide.

struct Grown {
    winrt::weak_ref<wux::FrameworkElement> image;
    wf::IInspectable width, height;   // the values before
    winrt::Windows::UI::Core::CoreDispatcher dispatcher{nullptr};
};

static std::vector<Grown> g_grown;   // under g_appliedLock
constexpr double kVolumeSize = 24;

static bool IsOurVolume(const wux::DependencyObject& image) {
    auto o = image;
    for (int i = 0; o && i < 10; i++) {
        std::wstring name(wux::Automation::AutomationProperties::GetName(o));
        if (name.rfind(L"Volume", 0) == 0 && (name.find(L'%') != std::wstring::npos || name.find(L"nessun dispositivo") != std::wstring::npos)) return true;
        o = wux::Media::VisualTreeHelper::GetParent(o);
    }
    return false;
}

static void DumpSizes(const wux::DependencyObject& o);

static void GrowIfOurs(const wux::FrameworkElement& image) {
    if (!g_live || !image || !IsOurVolume(image)) return;
    Grown g{winrt::make_weak(image), image.ReadLocalValue(wux::FrameworkElement::WidthProperty()),
            image.ReadLocalValue(wux::FrameworkElement::HeightProperty()), image.Dispatcher()};
    {
        std::lock_guard<std::mutex> lock(g_appliedLock);
        for (auto& x : g_grown)
            if (x.image.get() == image) return;
        std::erase_if(g_grown, [](const Grown& x) { return !x.image.get(); });
        g_grown.push_back(std::move(g));
    }
    image.Width(kVolumeSize);
    image.Height(kVolumeSize);
    DumpSizes(image);
}

// Looked at a moment later, when the taskbar has filled in the tooltip.
static void GrowSoon(const wux::FrameworkElement& el) {
    el.Dispatcher().RunAsync(winrt::Windows::UI::Core::CoreDispatcherPriority::Low, [weak = winrt::make_weak(el)] {
        try {
            GrowIfOurs(weak.get());
        } catch (...) {
        }
    });
}

// The taskbar builds the inside of an icon apart and hangs it in its place later: the picture is looked at now and again
// when it is loaded. The handler does nothing once the mod is stopped (the DLL stays in memory, see TapFactory).
static void GrowVolume(const wux::DependencyObject& o) {
    auto el = o.try_as<wux::FrameworkElement>();
    if (!el) return;
    el.Loaded([](wf::IInspectable const& sender, wux::RoutedEventArgs const&) {
        try {
            if (auto image = sender.try_as<wux::FrameworkElement>(); image && g_live) GrowSoon(image);
        } catch (...) {
        }
    });
    GrowSoon(el);
}

static void ShrinkVolume() {
    std::vector<Grown> list;
    {
        std::lock_guard<std::mutex> lock(g_appliedLock);
        list.swap(g_grown);
    }
    for (auto& g : list) {
        std::shared_ptr<void> done(CreateEventW(nullptr, TRUE, FALSE, nullptr), CloseHandle);
        try {
            g.dispatcher.RunAsync(winrt::Windows::UI::Core::CoreDispatcherPriority::Normal, [g, done] {
                try {
                    if (auto image = g.image.get()) {
                        auto back = [&](wux::DependencyProperty const& dp, wf::IInspectable const& v) {
                            if (v == wux::DependencyProperty::UnsetValue()) image.ClearValue(dp); else image.SetValue(dp, v);
                        };
                        back(wux::FrameworkElement::WidthProperty(), g.width);
                        back(wux::FrameworkElement::HeightProperty(), g.height);
                    }
                } catch (...) {
                }
                SetEvent(done.get());
            });
            WaitForSingleObject(done.get(), 5000);
        } catch (...) {
        }
    }
}

// ---- Start button -> OGD Start ----------------------------------------------------------------------
// OGD Start waits on a named event and shows itself when it is set. The left click on the Start button is
// taken before the button sees it (handlers on its inner panel run first, and a handled press never reaches
// the button), so the Windows Start menu does not open at all.

static const wchar_t kOgdStartShow[] = L"Local\\OGD.RetroShell.Start.Show";

struct StartHook {
    winrt::weak_ref<wux::UIElement> element;
    winrt::event_token pressed, released;
    winrt::Windows::UI::Core::CoreDispatcher dispatcher{nullptr};
};

static std::vector<StartHook> g_startHooks;   // under g_appliedLock
static bool g_ogdStartWasOpen;
static bool g_takeClick;   // this press is ours: the release opens OGD Start

// The choice made with the switch in OGD Start (1 = the Windows Start menu). Shift inverts it for one click.
static bool WantOgdStart() {
    DWORD v = 0, size = sizeof(v);
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\OGD\\RetroShell\\Start", L"StartWindows", RRF_RT_REG_DWORD, nullptr, &v, &size);
    bool ogd = v != 1;
    if (GetKeyState(VK_SHIFT) & 0x8000) ogd = !ogd;
    return ogd;
}

static bool OgdStartRunning() {
    HANDLE ev = OpenEventW(EVENT_MODIFY_STATE, FALSE, kOgdStartShow);
    if (!ev) return false;
    CloseHandle(ev);
    return true;
}

// Is the menu on screen right now? By title too: the settings and "Proprietà del computer" are the same program.
static bool OgdStartOpen() {
    struct Ctx { bool open; } ctx{false};
    EnumWindows([](HWND h, LPARAM lp) -> BOOL {
        wchar_t title[16];
        if (!IsWindowVisible(h) || !GetWindowTextW(h, title, 16) || wcscmp(title, L"OGD Start") != 0) return TRUE;
        DWORD pid = 0;
        GetWindowThreadProcessId(h, &pid);
        HANDLE proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
        if (!proc) return TRUE;
        wchar_t path[MAX_PATH];
        DWORD len = MAX_PATH;
        bool ours = QueryFullProcessImageNameW(proc, 0, path, &len) &&
                    _wcsicmp(wcsrchr(path, L'\\') ? wcsrchr(path, L'\\') + 1 : path, L"OGD-Start.exe") == 0;
        CloseHandle(proc);
        RECT r;
        if (ours && GetWindowRect(h, &r) && r.right - r.left > 200 && r.bottom - r.top > 200) {
            reinterpret_cast<Ctx*>(lp)->open = true;
            return FALSE;
        }
        return TRUE;
    }, reinterpret_cast<LPARAM>(&ctx));
    return ctx.open;
}

// Runs our code inside a XAML event: no error may get out of it. No Wh_Log here: a handler can still be called for a
// moment after the mod has stopped.
template <class F>
static void NoThrow(F&& f) noexcept {
    try {
        f();
    } catch (...) {
    }
}

static void HookStartButton(const wux::DependencyObject& o) {
    auto el = o.try_as<wux::UIElement>();
    if (!el) return;
    {
        std::lock_guard<std::mutex> lock(g_appliedLock);
        for (auto& h : g_startHooks)
            if (h.element.get() == el) return;
    }
    StartHook h;
    h.element = winrt::make_weak(el);
    h.dispatcher = el.Dispatcher();
    // 27/12/2026: an error that leaves one of these handlers reaches XAML, which closes explorer.exe on purpose
    // (0xc000027b in Windows.UI.Xaml.dll). NoThrow stops it here: at worst that click stays with Windows.
    h.pressed = el.PointerPressed([](wf::IInspectable const& sender, wux::Input::PointerRoutedEventArgs const& e) { NoThrow([&] {
        if (!g_startOgd || !OgdStartRunning()) return;
        auto ui = sender.try_as<wux::UIElement>();
        g_takeClick = false;
        if (!ui || !e.GetCurrentPoint(ui).Properties().IsLeftButtonPressed() || !WantOgdStart()) return;
        g_ogdStartWasOpen = OgdStartOpen();
        e.Handled(true);
        g_takeClick = true;   // last: only a press that Windows did not get
    }); });
    h.released = el.PointerReleased([](wf::IInspectable const& sender, wux::Input::PointerRoutedEventArgs const& e) { NoThrow([&] {
        if (!g_startOgd || !g_takeClick || !OgdStartRunning()) return;
        g_takeClick = false;
        auto ui = sender.try_as<wux::UIElement>();
        if (!ui || e.GetCurrentPoint(ui).Properties().PointerUpdateKind() !=
                       winrt::Windows::UI::Input::PointerUpdateKind::LeftButtonReleased)
            return;
        e.Handled(true);
        if (g_ogdStartWasOpen) return;   // it was open: this click closes it (it hides itself on deactivation)
        if (HANDLE ev = OpenEventW(EVENT_MODIFY_STATE, FALSE, kOgdStartShow)) {
            SetEvent(ev);
            CloseHandle(ev);
        }
    }); });
    std::lock_guard<std::mutex> lock(g_appliedLock);
    g_startHooks.push_back(std::move(h));
    g_appliedCount++;
}

static void UnhookStartButtons() {
    std::vector<StartHook> list;
    {
        std::lock_guard<std::mutex> lock(g_appliedLock);
        list.swap(g_startHooks);
    }
    for (auto& h : list) {
        if (!h.dispatcher) continue;
        // The job owns its data, as in RestoreLook: if the taskbar is busy and we stop waiting, it still runs later
        // (27/12/2026: it used a list and an event already gone).
        std::shared_ptr<void> done(CreateEventW(nullptr, TRUE, FALSE, nullptr), CloseHandle);
        try {
            h.dispatcher.RunAsync(winrt::Windows::UI::Core::CoreDispatcherPriority::Normal, [h, done] {
                try {
                    if (auto el = h.element.get()) {
                        el.PointerPressed(h.pressed);
                        el.PointerReleased(h.released);
                    }
                } catch (...) {
                }
                SetEvent(done.get());
            });
            if (WaitForSingleObject(done.get(), 5000) != WAIT_OBJECT_0) Wh_Log(L"pulsante Start: thread dell'interfaccia occupato");
        } catch (...) {
        }
    }
}

// 2.0.1.6: the Windows 10 taskbar of ExplorerPatcher has no XAML: its Start button is a plain window of class "Start".
// Same rule as above: the press is ours only if OGD Start is running and chosen; the right click is never touched.
static std::vector<HWND> g_classicStarts;   // our thread only, then the uninit when the thread is gone
static bool g_takeClassic;

static bool ClassicPress() {
    g_takeClassic = g_startOgd && OgdStartRunning() && WantOgdStart();
    if (g_takeClassic) g_ogdStartWasOpen = OgdStartOpen();
    return g_takeClassic;
}

static bool ClassicRelease() {
    if (!g_takeClassic) return false;
    g_takeClassic = false;
    if (g_ogdStartWasOpen) return true;   // it was open: this click closes it
    if (HANDLE ev = OpenEventW(EVENT_MODIFY_STATE, FALSE, kOgdStartShow)) {
        SetEvent(ev);
        CloseHandle(ev);
    }
    return true;
}

static LRESULT CALLBACK ClassicStartProc(HWND w, UINT msg, WPARAM wp, LPARAM lp, DWORD_PTR) {
    switch (msg) {
        case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK:
            if (ClassicPress()) return 0;
            break;
        case WM_POINTERDOWN:   // touch, or the mouse where Windows sends it as a pointer
            if (IS_POINTER_FIRSTBUTTON_WPARAM(wp) && ClassicPress()) return 0;
            break;
        case WM_LBUTTONUP: case WM_POINTERUP:
            if (ClassicRelease()) return 0;
            break;
    }
    return DefSubclassProc(w, msg, wp, lp);
}

static void HookClassicStart(HWND bar) {
    DWORD pid = 0;
    GetWindowThreadProcessId(bar, &pid);
    HWND start = pid == GetCurrentProcessId() ? FindWindowExW(bar, nullptr, L"Start", nullptr) : nullptr;
    // The Windows 11 taskbar may keep the old button too, but hidden.
    if (!start || !IsWindowVisible(start)) return;
    if (std::find(g_classicStarts.begin(), g_classicStarts.end(), start) != g_classicStarts.end()) return;
    if (WindhawkUtils::SetWindowSubclassFromAnyThread(start, ClassicStartProc, 0)) g_classicStarts.push_back(start);
}

static void HookClassicStarts() {
    std::erase_if(g_classicStarts, [](HWND w) { return !IsWindow(w); });
    if (HWND bar = FindWindowW(L"Shell_TrayWnd", nullptr)) HookClassicStart(bar);
    for (HWND bar = nullptr; (bar = FindWindowExW(nullptr, bar, L"Shell_SecondaryTrayWnd", nullptr));) HookClassicStart(bar);
}

static void UnhookClassicStarts() {
    for (HWND w : g_classicStarts)
        if (IsWindow(w)) WindhawkUtils::RemoveWindowSubclassFromAnyThread(w, ClassicStartProc);
    g_classicStarts.clear();
}

static bool IsStartPanel(InstanceHandle handle, const Node& n) {
    if (!TypeMatches(L"TaskListButtonPanel", n.type) || n.name != L"ExperienceToggleButtonRootPanel") return false;
    // An ancestor must be the Start button (LaunchListButton); the search stops after a few levels.
    InstanceHandle h = n.parent;
    for (int depth = 0; depth < 6 && h; depth++) {
        auto it = g_tree.find(h);
        if (it == g_tree.end()) return false;
        if (it->second.name == L"LaunchListButton") return true;
        h = it->second.parent;
    }
    return false;
}

// The picture of a notification icon (the ones of Windows itself are characters of a font, not pictures), or a picture
// not hung in the taskbar yet, which may become one.
static bool IsTrayImage(const Node& n) {
    if (!TypeMatches(L"Image", n.type)) return false;
    InstanceHandle h = n.parent;
    for (int depth = 0; depth < 4 && h; depth++) {
        auto it = g_tree.find(h);
        if (it == g_tree.end()) return true;
        if (TypeMatches(L"ImageIconContent", it->second.type)) return true;
        h = it->second.parent;
    }
    return !h;
}

// Puts back every value and element of ours (the click on the Start button is not part of the look: it stays).
static void RestoreLook() {
    RemoveAdded();
    std::vector<Applied> list;
    {
        std::lock_guard<std::mutex> lock(g_appliedLock);
        list.swap(g_applied);
    }
    // Each element is restored on its own UI thread; we wait for every thread before the DLL goes away.
    while (!list.empty()) {
        auto dispatcher = list.back().dispatcher;
        // The job owns its list: if the thread is busy and we stop waiting, it still works on valid data.
        auto batch = std::make_shared<std::vector<Applied>>();
        std::vector<Applied> rest;
        for (auto& a : list) (a.dispatcher == dispatcher ? *batch : rest).push_back(std::move(a));
        list.swap(rest);
        if (!dispatcher) continue;
        std::shared_ptr<void> done(CreateEventW(nullptr, TRUE, FALSE, nullptr), CloseHandle);
        try {
            dispatcher.RunAsync(winrt::Windows::UI::Core::CoreDispatcherPriority::Normal, [batch, done] {
                for (size_t i = batch->size(); i-- > 0;) {
                    auto& a = (*batch)[i];
                    try {
                        auto o = a.element.get();
                        if (!o) continue;
                        if (a.previous == wux::DependencyProperty::UnsetValue())
                            o.ClearValue(a.property);
                        else
                            o.SetValue(a.property, a.previous);
                    } catch (...) {
                    }
                }
                SetEvent(done.get());
            });
            if (WaitForSingleObject(done.get(), 5000) != WAIT_OBJECT_0) Wh_Log(L"ripristino: thread dell'interfaccia occupato");
        } catch (...) {
        }
    }
}

static void RestoreAll() {
    UnhookClassicStarts();
    UnhookStartButtons();
    ShrinkVolume();
    RestoreLook();
}

// ---------------- theme change on the fly ----------------

// The elements that some theme styles, remembered when XAML shows them: a new theme is applied to these.
struct Known {
    winrt::weak_ref<wux::DependencyObject> element;
    winrt::Windows::UI::Core::CoreDispatcher dispatcher{nullptr};
};

static std::unordered_map<InstanceHandle, Known> g_known;   // under g_treeLock

// Rules and inserts of the theme in use for one element. Called with g_treeLock held.
static void FindHits(const RuleSet& set, InstanceHandle handle, std::vector<const Rule*>& hits, std::vector<const Insert*>& inserts) {
    for (auto& r : set.rules)
        if (RuleMatches(r, handle)) hits.push_back(&r);
    for (auto& ins : set.inserts)
        if (ChainMatches(ins.chain, handle)) inserts.push_back(&ins);
}

// On the theme thread. The new rules go in first: elements born from here on already get them.
static void OnThemeChanged() {
    auto set = BuildRules(g_theme);
    {
        std::lock_guard<std::mutex> lock(g_treeLock);
        g_set = set;
    }
    RestoreLook();
    std::vector<std::pair<InstanceHandle, Known>> list;
    {
        std::lock_guard<std::mutex> lock(g_treeLock);
        for (auto& k : g_known) list.push_back(k);
    }
    // One job for each UI thread. The job owns all it uses: it is safe even if we stop waiting for it.
    while (!list.empty()) {
        auto dispatcher = list.back().second.dispatcher;
        auto batch = std::make_shared<std::vector<std::pair<InstanceHandle, Known>>>();
        std::vector<std::pair<InstanceHandle, Known>> rest;
        for (auto& k : list) (k.second.dispatcher == dispatcher ? *batch : rest).push_back(k);
        list.swap(rest);
        if (!dispatcher) continue;
        std::shared_ptr<void> done(CreateEventW(nullptr, TRUE, FALSE, nullptr), CloseHandle);
        try {
            dispatcher.RunAsync(winrt::Windows::UI::Core::CoreDispatcherPriority::Normal, [batch, set, done] {
                for (auto& [handle, known] : *batch) {
                    if (!g_live) break;
                    try {
                        auto o = known.element.get();
                        if (!o) continue;
                        std::vector<const Rule*> hits;
                        std::vector<const Insert*> inserts;
                        {
                            std::lock_guard<std::mutex> lock(g_treeLock);
                            FindHits(*set, handle, hits, inserts);
                        }
                        for (auto* r : hits) ApplySetters(o, *r);
                        for (auto* ins : inserts) InsertNextTo(o, *ins);
                    } catch (...) {
                    }
                }
                SetEvent(done.get());
            });
            if (WaitForSingleObject(done.get(), 5000) != WAIT_OBJECT_0) Wh_Log(L"tema: thread dell'interfaccia occupato");
        } catch (...) {
        }
    }
    Wh_Log(L"tema applicato: %d", (int)g_theme);
}

// ---------------- diagnosis: the tree, written to a file ----------------

// Plain Win32 writes in UTF-8: the CRT wide-text mode wrote nothing inside explorer.
static HANDLE g_dump = INVALID_HANDLE_VALUE;

static bool OpenDump() {
    if (g_dump == INVALID_HANDLE_VALUE) {
        WCHAR dir[MAX_PATH];
        if (!ExpandEnvironmentStringsW(L"%LOCALAPPDATA%\\OGD\\RetroShell\\Stile", dir, MAX_PATH)) return false;
        SHCreateDirectoryExW(nullptr, dir, nullptr);
        WCHAR path[MAX_PATH];
        swprintf(path, MAX_PATH, L"%s\\albero-explorer-%lu.txt", dir, GetCurrentProcessId());
        g_dump = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    }
    return g_dump != INVALID_HANDLE_VALUE;
}

static void DumpWrite(const std::wstring& line) {
    int n = WideCharToMultiByte(CP_UTF8, 0, line.c_str(), (int)line.size(), nullptr, 0, nullptr, nullptr);
    if (n <= 0) return;
    std::string utf8(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, line.c_str(), (int)line.size(), utf8.data(), n, nullptr, nullptr);
    DWORD written;
    WriteFile(g_dump, utf8.data(), (DWORD)utf8.size(), &written, nullptr);
}

static void CloseDump() {
    if (g_dump != INVALID_HANDLE_VALUE) CloseHandle(g_dump);
    g_dump = INVALID_HANDLE_VALUE;
}

// A "#" line in the diagnosis file (called with g_treeLock held).
static void DumpNote(PCWSTR text, unsigned code) {
    if (!g_dumpTree || !OpenDump()) return;
    WCHAR buf[160];
    swprintf(buf, 160, L"# %s: %08X\r\n", text, code);
    DumpWrite(buf);
}

static void DumpLine(InstanceHandle handle, const Node& n) {
    if (!OpenDump()) return;
    int depth = 0;
    for (InstanceHandle h = n.parent; depth < 200; depth++) {
        auto it = g_tree.find(h);
        if (it == g_tree.end()) break;
        h = it->second.parent;
    }
    std::wstring line(depth * 2, L' ');
    line += n.type;
    if (!n.name.empty()) line += L"#" + n.name;
    line += L"\r\n";
    DumpWrite(line);
    (void)handle;
}

// Sizes from an element up, for the diagnosis file.
static void DumpSizes(const wux::DependencyObject& o) {
    if (!g_dumpTree) return;
    if (auto el = o.try_as<wux::FrameworkElement>()) el.UpdateLayout();
    std::lock_guard<std::mutex> lock(g_treeLock);
    if (!OpenDump()) return;
    auto x = o;
    for (int i = 0; x && i < 10; i++, x = wux::Media::VisualTreeHelper::GetParent(x)) {
        auto el = x.try_as<wux::FrameworkElement>();
        if (!el) continue;
        WCHAR size[64];
        swprintf(size, 64, L": %d x %d\r\n", (int)el.ActualWidth(), (int)el.ActualHeight());
        DumpWrite(L"# misura " + std::wstring(winrt::get_class_name(x)) + size);
    }
}

// ---------------- XAML diagnostics ----------------

// One connection to XAML for each explorer.exe, shared by every copy of the mod loaded in it (22/12/2026).
// Asking XAML a second time to describe the tree it already has (AdviseVisualTreeChange) can end explorer.exe: XAML
// stops the process on purpose (0xc000027b, E_INVALIDARG) when one of its roots is no longer valid. It happened at the
// updates of the mod. So the first copy that connects is the HOST: its DLL stays in memory, it keeps receiving the
// changes and keeps the list of the elements. A copy that comes later (update, options changed) takes that connection
// over instead of opening another one.
// The host part runs even after its own mod was stopped: it must never call a Wh_* function.

struct HostNode {
    InstanceHandle parent;
    std::wstring type, name;
    DWORD thread;
};

// The client: where the changes go. Plain types only, two different builds of the mod talk through this.
using HostClient = void(__cdecl*)(InstanceHandle parent, InstanceHandle handle, PCWSTR type, PCWSTR name, int removed);
using HostVisit = void(__cdecl*)(void* ctx, InstanceHandle parent, InstanceHandle handle, PCWSTR type, PCWSTR name, void* dispatcherAbi);

struct HostApi {
    DWORD size;
    DWORD version;   // 1: change it when a field or a signature changes
    IXamlDiagnostics* diag;
    BOOL(__cdecl* setClient)(HostClient client);
    void(__cdecl* visit)(HostVisit visit, void* ctx);
};

static winrt::com_ptr<IXamlDiagnostics> g_hostDiag;
static std::mutex g_hostLock;
static std::unordered_map<InstanceHandle, HostNode> g_hostNodes;                              // under g_hostLock
static std::unordered_map<DWORD, winrt::Windows::UI::Core::CoreDispatcher> g_hostDispatchers;   // under g_hostLock
static std::atomic<HostClient> g_hostClient{nullptr};
static std::atomic<int> g_hostCalls{0};

// Returns once no call to the previous client is running any more (FALSE: still running after 5 seconds).
static BOOL __cdecl HostSetClient(HostClient client) {
    g_hostClient = client;
    if (client) return TRUE;
    for (int i = 0; i < 500 && g_hostCalls; i++) Sleep(10);
    return g_hostCalls == 0;
}

static void __cdecl HostVisitAll(HostVisit visit, void* ctx) {
    std::lock_guard<std::mutex> lock(g_hostLock);
    for (auto& [handle, n] : g_hostNodes) {
        auto d = g_hostDispatchers.find(n.thread);
        visit(ctx, n.parent, handle, n.type.c_str(), n.name.c_str(), d == g_hostDispatchers.end() ? nullptr : winrt::get_abi(d->second));
    }
}

static HostApi g_hostApi;

class TreeWatcher final : public IVisualTreeServiceCallback2 {
public:
    ULONG STDMETHODCALLTYPE AddRef() override { return 1; }
    ULONG STDMETHODCALLTYPE Release() override { return 1; }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** out) override {
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IVisualTreeServiceCallback) ||
            riid == __uuidof(IVisualTreeServiceCallback2)) {
            *out = static_cast<IVisualTreeServiceCallback2*>(this);
            return S_OK;
        }
        *out = nullptr;
        return E_NOINTERFACE;
    }

    HRESULT STDMETHODCALLTYPE OnVisualTreeChange(ParentChildRelation relation, VisualElement element,
                                                 VisualMutationType mutation) override {
        PCWSTR type = element.Type ? element.Type : L"", name = element.Name ? element.Name : L"";
        try {
            DWORD thread = GetCurrentThreadId();
            bool newThread = false;
            {
                std::lock_guard<std::mutex> lock(g_hostLock);
                if (mutation == Remove) {
                    g_hostNodes.erase(element.Handle);
                } else {
                    g_hostNodes[element.Handle] = {relation.Parent, type, name, thread};
                    newThread = !g_hostDispatchers.count(thread);
                }
            }
            if (newThread && g_hostDiag) {
                winrt::com_ptr<IInspectable> insp;
                if (SUCCEEDED(g_hostDiag->GetIInspectableFromHandle(element.Handle, insp.put()))) {
                    if (auto o = insp.try_as<wux::DependencyObject>()) {
                        auto d = o.Dispatcher();
                        std::lock_guard<std::mutex> lock(g_hostLock);
                        if (d) g_hostDispatchers.insert_or_assign(thread, d);
                    }
                }
            }
        } catch (...) {
        }
        g_hostCalls++;   // before reading the client: HostSetClient(nullptr) waits for this to go back to zero
        try {
            if (HostClient client = g_hostClient) client(relation.Parent, element.Handle, type, name, mutation == Remove);
        } catch (...) {
        }
        g_hostCalls--;
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE OnElementStateChanged(InstanceHandle, VisualElementState, LPCWSTR) override {
        return S_OK;
    }
};

static TreeWatcher g_watcher;

// The client side: this copy of the mod, whoever holds the connection.
static winrt::com_ptr<IXamlDiagnostics> g_diag;
static const HostApi* g_host;

// Runs on the UI thread of the element.
static void Process(InstanceHandle handle, const Node& n) {
    std::vector<const Rule*> hits;
    std::vector<const Insert*> inserts;
    bool startPanel = false, known = false, tray = false;
    std::shared_ptr<const RuleSet> set;   // keeps hits and inserts valid
    {
        std::lock_guard<std::mutex> lock(g_treeLock);
        set = g_set;
        if (set) FindHits(*set, handle, hits, inserts);
        for (auto& chain : g_allChains)
            if (ChainMatches(chain, handle)) { known = true; break; }
        startPanel = IsStartPanel(handle, n);
        tray = IsTrayImage(n);
    }
    auto diag = g_diag;
    if ((hits.empty() && inserts.empty() && !startPanel && !known && !tray) || !diag) return;
    winrt::com_ptr<IInspectable> insp;
    if (FAILED(diag->GetIInspectableFromHandle(handle, insp.put()))) return;
    auto o = insp.try_as<wux::DependencyObject>();
    if (!o) return;
    if (known) {
        std::lock_guard<std::mutex> lock(g_treeLock);
        g_known[handle] = {winrt::make_weak(o), o.Dispatcher()};
    }
    for (auto* r : hits) ApplySetters(o, *r);
    for (auto* ins : inserts) InsertNextTo(o, *ins);
    if (startPanel) HookStartButton(o);
    if (tray) GrowVolume(o);
}

static void __cdecl OnTreeChange(InstanceHandle parent, InstanceHandle handle, PCWSTR type, PCWSTR name, int removed) {
    try {
        if (removed) {
            std::lock_guard<std::mutex> lock(g_treeLock);
            g_tree.erase(handle);
            g_known.erase(handle);
            return;
        }
        Node n{parent, type, name};
        {
            std::lock_guard<std::mutex> lock(g_treeLock);
            g_tree[handle] = n;
            if (g_dumpTree) DumpLine(handle, n);
        }
        Process(handle, n);
    } catch (...) {
    }
}

static unsigned DistinctApplied();

// Takes over the connection of the copy that was here before: the changes from now on, and the elements already there.
static bool TakeOver(const HostApi* host) {
    struct Item { InstanceHandle handle; Node node; winrt::Windows::UI::Core::CoreDispatcher dispatcher{nullptr}; };
    std::vector<Item> items;
    g_host = host;
    g_diag.copy_from(host->diag);
    host->setClient(OnTreeChange);
    host->visit([](void* ctx, InstanceHandle parent, InstanceHandle handle, PCWSTR type, PCWSTR name, void* dispatcher) {
        Item it{handle, {parent, type, name}};
        if (dispatcher) winrt::copy_from_abi(it.dispatcher, dispatcher);
        static_cast<std::vector<Item>*>(ctx)->push_back(std::move(it));
    }, &items);
    {
        // All in place before the first rule: a rule looks at the parents too.
        std::lock_guard<std::mutex> lock(g_treeLock);
        for (auto& it : items) g_tree.emplace(it.handle, it.node);
        DumpNote(L"collegamento ripreso, elementi", (unsigned)items.size());
        if (g_dumpTree) for (auto& it : items) DumpLine(it.handle, it.node);
    }
    while (!items.empty()) {
        auto dispatcher = items.back().dispatcher;
        auto batch = std::make_shared<std::vector<Item>>();
        std::vector<Item> rest;
        for (auto& it : items) (it.dispatcher == dispatcher ? *batch : rest).push_back(std::move(it));
        items.swap(rest);
        if (!dispatcher) continue;
        std::shared_ptr<void> done(CreateEventW(nullptr, TRUE, FALSE, nullptr), CloseHandle);
        try {
            dispatcher.RunAsync(winrt::Windows::UI::Core::CoreDispatcherPriority::Normal, [batch, done] {
                for (auto& it : *batch) {
                    if (!g_live) break;
                    try {
                        Process(it.handle, it.node);
                    } catch (...) {
                    }
                }
                SetEvent(done.get());
            });
            if (WaitForSingleObject(done.get(), 5000) != WAIT_OBJECT_0) Wh_Log(L"thread dell'interfaccia occupato");
        } catch (...) {
        }
    }
    std::lock_guard<std::mutex> lock(g_treeLock);
    DumpNote(L"valori impostati", (unsigned)g_appliedCount);
    DumpNote(L"valori diversi", DistinctApplied());
    return true;
}

static HANDLE g_stop;   // set when the mod stops

// For the diagnosis file: how many different values are in place now (the plain count also has the repeated ones).
static unsigned DistinctApplied() {
    std::lock_guard<std::mutex> lock(g_appliedLock);
    std::vector<std::pair<void*, void*>> seen;
    for (auto& a : g_applied)
        if (auto o = a.element.get()) seen.push_back({winrt::get_abi(o), winrt::get_abi(a.property)});
    std::sort(seen.begin(), seen.end());
    return (unsigned)(std::unique(seen.begin(), seen.end()) - seen.begin());
}

static HMODULE ThisModule() {
    HMODULE m = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       (LPCWSTR)&ThisModule, &m);
    return m;
}

// XAML loads our DLL as its "TAP" and gives the diagnostics object to SetSite.
class Tap final : public IObjectWithSite {
public:
    ULONG STDMETHODCALLTYPE AddRef() override { return 1; }
    ULONG STDMETHODCALLTYPE Release() override { return 1; }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** out) override {
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IObjectWithSite)) {
            *out = static_cast<IObjectWithSite*>(this);
            return S_OK;
        }
        *out = nullptr;
        return E_NOINTERFACE;
    }
    HRESULT STDMETHODCALLTYPE SetSite(IUnknown* site) override {
        if (!site) return S_OK;
        if (g_hostDiag) return S_OK;   // one connection only
        // Loading the TAP took a reference on this DLL and it is kept on purpose: XAML holds on to our objects
        // after the mod stops, and calling them in an unloaded DLL crashed explorer (17/12/2026). The first copy
        // stays in memory, as the host, until explorer restarts.
        if (FAILED(site->QueryInterface(__uuidof(IXamlDiagnostics), g_hostDiag.put_void()))) return S_OK;
        g_hostApi = {sizeof(HostApi), 1, g_hostDiag.get(), HostSetClient, HostVisitAll};
        g_diag = g_hostDiag;
        g_host = &g_hostApi;
        // Advising from this thread can hang the UI thread: it is done from a thread of its own.
        HANDLE t = CreateThread(nullptr, 0, [](LPVOID) -> DWORD {
            winrt::com_ptr<IVisualTreeService3> svc;
            if (SUCCEEDED(g_hostDiag->QueryInterface(__uuidof(IVisualTreeService3), svc.put_void()))) {
                HRESULT hr = svc->AdviseVisualTreeChange(&g_watcher);
                // The existing tree has been sent by now: write down how it went.
                std::lock_guard<std::mutex> lock(g_treeLock);
                if (g_hostClient != OnTreeChange) return 0;   // the mod was stopped in the meantime
                DumpNote(L"AdviseVisualTreeChange", (unsigned)hr);
                DumpNote(L"elementi visti", (unsigned)g_tree.size());
                DumpNote(L"valori impostati", (unsigned)g_appliedCount);
                DumpNote(L"valori diversi", DistinctApplied());
            }
            return 0;
        }, nullptr, 0, nullptr);
        if (t) CloseHandle(t);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetSite(REFIID riid, void** out) override {
        if (!g_hostDiag) { *out = nullptr; return E_FAIL; }
        return g_hostDiag->QueryInterface(riid, out);
    }
};

static Tap g_tap;

class TapFactory final : public IClassFactory {
public:
    ULONG STDMETHODCALLTYPE AddRef() override { return 1; }
    ULONG STDMETHODCALLTYPE Release() override { return 1; }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** out) override {
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IClassFactory)) {
            *out = static_cast<IClassFactory*>(this);
            return S_OK;
        }
        *out = nullptr;
        return E_NOINTERFACE;
    }
    HRESULT STDMETHODCALLTYPE CreateInstance(IUnknown* outer, REFIID riid, void** out) override {
        if (outer) { *out = nullptr; return CLASS_E_NOAGGREGATION; }
        return g_tap.QueryInterface(riid, out);
    }
    HRESULT STDMETHODCALLTYPE LockServer(BOOL) override { return S_OK; }
};

static TapFactory g_factory;

// {6F2D9A41-0B7E-4C3A-9E15-7D0A4B2C8E31}: the class XAML asks this DLL for.
static constexpr CLSID kTapClsid = {0x6f2d9a41, 0x0b7e, 0x4c3a, {0x9e, 0x15, 0x7d, 0x0a, 0x4b, 0x2c, 0x8e, 0x31}};

// XAML finds these two by name, so they are exported explicitly (the automatic export leaves out Dll* names).
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdll-attribute-on-redeclaration"
__declspec(dllexport) STDAPI DllGetClassObject(REFCLSID clsid, REFIID riid, LPVOID* out) {
    if (clsid != kTapClsid) { *out = nullptr; return CLASS_E_CLASSNOTAVAILABLE; }
    return g_factory.QueryInterface(riid, out);
}

__declspec(dllexport) STDAPI DllCanUnloadNow() {
    return S_FALSE;   // Windhawk unloads the mod, not COM
}

// The connection this DLL holds, or nullptr. Looked up by name by the copies of the mod that come later.
extern "C" __declspec(dllexport) const void* __cdecl OgdXamlHost() {
    return g_hostDiag && g_hostApi.diag ? &g_hostApi : nullptr;
}
#pragma clang diagnostic pop

using InitXamlDiagEx = HRESULT(WINAPI*)(LPCWSTR, DWORD, LPCWSTR, LPCWSTR, CLSID, LPCWSTR);

// The other copies of the mod in this process. *old: one from before the shared connection (up to 1.0.1.0), still in
// memory because it was connected.
static const HostApi* FindHost(bool* old) {
    *old = false;
    HMODULE mods[2048];
    DWORD bytes = 0;
    if (!K32EnumProcessModules(GetCurrentProcess(), mods, sizeof(mods), &bytes)) return nullptr;
    const HostApi* found = nullptr;
    for (DWORD i = 0; i < bytes / sizeof(HMODULE) && i < 2048; i++) {
        WCHAR path[MAX_PATH];
        DWORD n = GetModuleFileNameW(mods[i], path, MAX_PATH);
        PCWSTR file = n && n < MAX_PATH ? wcsrchr(path, L'\\') : nullptr;
        if (!file || _wcsnicmp(file + 1, L"local@ogd-", 10) != 0) continue;
        if (auto get = (const void*(__cdecl*)())GetProcAddress(mods[i], "OgdXamlHost")) {
            auto api = static_cast<const HostApi*>(get());
            if (api && api->version == 1 && api->size >= sizeof(HostApi)) found = api;
            else if (api) *old = true;   // a connection we cannot talk to
        } else if (mods[i] != ThisModule() && GetProcAddress(mods[i], "DllGetClassObject")) {
            *old = true;
        }
    }
    return found;
}

static bool Connect() {
    // Whatever happens next, this DLL has given XAML code of its own (handlers, jobs): it stays in memory.
    HMODULE pin;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, (LPCWSTR)&ThisModule, &pin);
    bool old = false;
    for (int i = 0; i < 20; i++) {
        if (auto host = FindHost(&old)) return TakeOver(host);
        if (!old || WaitForSingleObject(g_stop, 500) == WAIT_OBJECT_0) break;   // an old copy that is just leaving goes away
    }
    if (old) {
        Wh_Log(L"una versione precedente e ancora collegata: lo stile torna al prossimo avvio di Esplora risorse");
        std::lock_guard<std::mutex> lock(g_treeLock);
        DumpNote(L"versione precedente ancora collegata", 0);
        return false;
    }
    HostSetClient(OnTreeChange);
    HMODULE wux = GetModuleHandleW(L"Windows.UI.Xaml.dll");
    if (!wux) return false;
    auto init = (InitXamlDiagEx)GetProcAddress(wux, "InitializeXamlDiagnosticsEx");
    WCHAR self[MAX_PATH];
    DWORD n = GetModuleFileNameW(ThisModule(), self, MAX_PATH);
    if (!init || !n || n == MAX_PATH) return false;
    // XAML has one connection name per UI thread: try them in order until one is there.
    HRESULT hr = E_FAIL;
    for (int i = 1; i <= 10000; i++) {
        WCHAR name[64];
        swprintf(name, 64, L"VisualDiagConnection%d", i);
        hr = init(name, GetCurrentProcessId(), L"", self, kTapClsid, nullptr);
        if (hr != HRESULT_FROM_WIN32(ERROR_NOT_FOUND)) break;
    }
    Wh_Log(L"InitializeXamlDiagnosticsEx: %08X", (unsigned)hr);
    {
        std::lock_guard<std::mutex> lock(g_treeLock);
        DumpNote(L"InitializeXamlDiagnosticsEx", (unsigned)hr);
    }
    return SUCCEEDED(hr);
}

// ---------------- mod callbacks ----------------

static HANDLE g_thread;

// The taskbar may not be there yet when explorer starts, and its XAML even later (never, with ExplorerPatcher's
// taskbar): the XAML one is waited for up to two minutes. The classic buttons are looked for all the time, slowly:
// a new screen brings a new taskbar.
static DWORD WINAPI ConnectThread(LPVOID) {
    bool connected = false;
    for (int i = 0;; i++) {
        if (HWND bar = FindWindowW(L"Shell_TrayWnd", nullptr)) {
            DWORD pid = 0;
            GetWindowThreadProcessId(bar, &pid);
            if (pid != GetCurrentProcessId()) return 0;   // another explorer owns the taskbar
            if (!connected && i < 240 && GetModuleHandleW(L"Windows.UI.Xaml.dll")) {
                connected = true;
                Connect();
            }
            HookClassicStarts();
        }
        if (i >= 240 && !FindWindowW(L"Shell_TrayWnd", nullptr)) return 0;
        if (WaitForSingleObject(g_stop, i < 240 && !connected ? 500 : 3000) == WAIT_OBJECT_0) return 0;
    }
}

BOOL Init() {
    g_appliedCount = 0;
    g_live = true;
    LoadSettings();
    g_stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    g_thread = g_stop ? CreateThread(nullptr, 0, ConnectThread, nullptr, 0, nullptr) : nullptr;
    StartThemeWatch();
    return g_thread != nullptr;
}

void Uninit() {
    g_live = false;
    StopThemeWatch();
    if (g_stop) SetEvent(g_stop);
    if (g_thread) {
        WaitForSingleObject(g_thread, INFINITE);
        CloseHandle(g_thread);
    }
    // The connection stays open for the copy that comes next: we only stop listening.
    (g_host ? g_host->setClient : HostSetClient)(nullptr);
    RestoreAll();
    g_host = nullptr;
    g_diag = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_treeLock);
        g_tree.clear();
        g_known.clear();
        g_set = nullptr;
        CloseDump();
    }
    if (g_stop) CloseHandle(g_stop);
}
}  // namespace Stile

namespace Menu {
// ---------------- the theme (same block in ogd-stile and ogd-menu) ----------------
// The choice lives in HKCU\Software\OGD\RetroShell\Skin, value "Skin": the app and OGD Start write it, the mod
// listens to it and changes look at once, with no recompile and no administrator rights.

enum Theme { kWin10, kWin8, kWin7, kWinXp };

static constexpr wchar_t kThemeKey[] = L"Software\\OGD\\RetroShell\\Skin";
static constexpr wchar_t kThemeSetting[] = L"tema";   // in the single file this setting belongs to no group

static Theme ReadTheme() {
    static const wchar_t* const ids[] = {L"win10", L"win8", L"win7", L"winxp"};
    PCWSTR set = Wh_GetStringSetting(kThemeSetting);
    wchar_t id[16] = {};
    if (set && *set && wcscmp(set, L"app") != 0) {
        wcsncpy(id, set, 15);
    } else {
        DWORD size = sizeof(id);
        if (RegGetValueW(HKEY_CURRENT_USER, kThemeKey, L"Skin", RRF_RT_REG_SZ, nullptr, id, &size) != ERROR_SUCCESS) id[0] = 0;
    }
    Wh_FreeStringSetting(set);
    for (int i = 0; i < 4; i++)
        if (_wcsicmp(id, ids[i]) == 0) return (Theme)i;
    return kWin10;
}

static Theme g_theme;
static HANDLE g_themeStop, g_themeThread;
static void OnThemeChanged();

static DWORD WINAPI ThemeThread(LPVOID) {
    HKEY key;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, kThemeKey, 0, nullptr, 0, KEY_NOTIFY | KEY_QUERY_VALUE, nullptr, &key, nullptr) != ERROR_SUCCESS)
        return 0;
    HANDLE changed = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    HANDLE waits[] = {g_themeStop, changed};
    while (changed && RegNotifyChangeKeyValue(key, FALSE, REG_NOTIFY_CHANGE_LAST_SET, changed, TRUE) == ERROR_SUCCESS) {
        // Asked for the notification first, then read: a change in between is never lost.
        Theme now = ReadTheme();
        if (now != g_theme) {
            g_theme = now;
            OnThemeChanged();
        }
        if (WaitForMultipleObjects(2, waits, FALSE, INFINITE) != WAIT_OBJECT_0 + 1) break;
    }
    if (changed) CloseHandle(changed);
    RegCloseKey(key);
    return 0;
}

static void StartThemeWatch() {
    g_themeStop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    g_themeThread = g_themeStop ? CreateThread(nullptr, 0, ThemeThread, nullptr, 0, nullptr) : nullptr;
}

static void StopThemeWatch() {
    if (g_themeStop) SetEvent(g_themeStop);
    if (g_themeThread) {
        WaitForSingleObject(g_themeThread, INFINITE);
        CloseHandle(g_themeThread);
    }
    if (g_themeStop) CloseHandle(g_themeStop);
    g_themeStop = g_themeThread = nullptr;
}

// ---------------- settings ----------------

static bool g_flat, g_border, g_instant, g_title, g_everywhere, g_classicMenu, g_ribbon;

static void LoadSettings() {
    g_theme = ReadTheme();
    g_flat = Wh_GetIntSetting(L"menu.piatte") != 0;
    g_border = Wh_GetIntSetting(L"menu.bordo") != 0;
    g_instant = Wh_GetIntSetting(L"menu.istantanee") != 0;
    g_title = Wh_GetIntSetting(L"menu.titolo") != 0;
    g_everywhere = Wh_GetIntSetting(L"menu.ovunque") != 0;
    g_classicMenu = Wh_GetIntSetting(L"menu.menuClassico") != 0;
    g_ribbon = Wh_GetIntSetting(L"menu.multifunzione") != 0;
}

// ---------------- flat windows (documented DWM attributes, only windows of this process) ----------------

// Values from dwmapi.h (Windows 11 SDK), repeated so older headers build too.
constexpr DWORD kAttrCornerPreference = 33;  // DWMWA_WINDOW_CORNER_PREFERENCE
constexpr DWORD kAttrBorderColor = 34;       // DWMWA_BORDER_COLOR
constexpr DWORD kAttrCaptionColor = 35;      // DWMWA_CAPTION_COLOR
constexpr DWORD kAttrTextColor = 36;         // DWMWA_TEXT_COLOR
constexpr DWORD kAttrSystemBackdrop = 38;    // DWMWA_SYSTEMBACKDROP_TYPE
constexpr DWORD kAttrTransitionsOff = 3;     // DWMWA_TRANSITIONS_FORCEDISABLED
constexpr DWORD kColorDefault = 0xFFFFFFFF;  // DWMWA_COLOR_DEFAULT
constexpr int kCornerDefault = 0, kCornerDoNotRound = 1, kCornerRound = 2, kCornerRoundSmall = 3;
constexpr int kBackdropAuto = 0, kBackdropNone = 1;

enum class Kind { Ignore, Frame, Popup };

struct ClassRule {
    const wchar_t* name;
    Kind kind;
};

// Frame: File Explorer windows and dialogs (corners, no Mica, optional border). Popup: menus and tooltips (corners).
static const ClassRule kRules[] = {
    {L"CabinetWClass", Kind::Frame},          // File Explorer
    {L"ExploreWClass", Kind::Frame},          // File Explorer (legacy class)
    {L"#32770", Kind::Frame},                 // dialogs: properties, run, confirmations
    {L"OperationStatusWindow", Kind::Frame},  // copy/move progress
    {L"#32768", Kind::Popup},                 // Win32 menus (classic context menu included)
    {L"tooltips_class32", Kind::Popup},       // tooltips
    {L"DropDown", Kind::Popup},               // address bar / search drop-downs
    {L"ComboLBox", Kind::Popup},              // lists of combo boxes in dialogs
    {L"Auto-Suggest Dropdown", Kind::Popup},  // address bar auto-complete
};

// Never touched: shell surfaces and XAML/composition hosts.
static const wchar_t* const kDenyExact[] = {
    L"Shell_TrayWnd", L"Shell_SecondaryTrayWnd", L"Progman", L"WorkerW", L"NotifyIconOverflowWindow",
    L"TaskListThumbnailWnd", L"MultitaskingViewFrame", L"ForegroundStaging", L"Shell_InputSwitchTopLevelWindow",
    L"ApplicationFrameWindow", L"TopLevelWindowForOverflowXamlIsland", L"XamlExplorerHostIslandWindow",
};
static const wchar_t* const kDenyContains[] = {L"Xaml", L"Windows.UI.", L"DesktopWindowContentBridge", L"CoreWindow", L"OGD."};

static std::mutex g_lock;
static std::unordered_set<HWND> g_touched;   // windows we changed: put back when the mod stops
static HWND g_accented = nullptr;
static HANDLE g_flatThread = nullptr;
static DWORD g_flatThreadId = 0;

// Windows 10 drew a 1 px border in the accent colour. DwmGetColorizationColor gives 0xAARRGGBB, DWM wants COLORREF.
static DWORD AccentAsColorRef() {
    DWORD argb = 0;
    BOOL opaque = FALSE;
    if (FAILED(DwmGetColorizationColor(&argb, &opaque))) return kColorDefault;
    return RGB((argb >> 16) & 0xFF, (argb >> 8) & 0xFF, argb & 0xFF);
}

// How each theme draws the windows (in the order of Theme). kAccent = the user's accent colour, as Windows 10 did.
constexpr DWORD kAccent = 0xFFFFFFFE;
struct WindowLook {
    int corner, popupCorner;
    DWORD border, caption;
};
static const WindowLook kLooks[] = {
    {kCornerDoNotRound, kCornerDoNotRound, kAccent, kAccent},
    {kCornerDoNotRound, kCornerDoNotRound, RGB(0x4F, 0xB3, 0xA9), RGB(0x4F, 0xB3, 0xA9)},
    {kCornerRound, kCornerRoundSmall, RGB(0x7F, 0xA9, 0xCC), RGB(0xA9, 0xCB, 0xE8)},
    {kCornerRound, kCornerDoNotRound, RGB(0x1C, 0x55, 0xD6), RGB(0x1C, 0x55, 0xD6)},
};
static DWORD ThemeColor(DWORD c) { return c == kAccent ? AccentAsColorRef() : c; }

static bool IsDenied(const wchar_t* name) {
    for (const wchar_t* d : kDenyExact)
        if (wcscmp(name, d) == 0) return true;
    for (const wchar_t* d : kDenyContains)
        if (wcsstr(name, d)) return true;
    return false;
}

static Kind ClassifyWindow(HWND w) {
    wchar_t name[128] = {};
    if (!GetClassNameW(w, name, (int)std::size(name)) || IsDenied(name)) return Kind::Ignore;
    for (const ClassRule& r : kRules)
        if (wcscmp(name, r.name) == 0) return r.kind;
    if (g_everywhere) {
        // Any other real window of explorer.exe: full title bar, not a composition surface.
        LONG_PTR style = GetWindowLongPtrW(w, GWL_STYLE), ex = GetWindowLongPtrW(w, GWL_EXSTYLE);
        if ((style & WS_CAPTION) == WS_CAPTION && !(style & WS_CHILD) && !(ex & WS_EX_NOREDIRECTIONBITMAP)) return Kind::Frame;
    }
    return Kind::Ignore;
}

static bool IsOurTopLevel(HWND w) {
    if (!w || !IsWindow(w) || GetAncestor(w, GA_ROOT) != w) return false;
    DWORD pid = 0;
    GetWindowThreadProcessId(w, &pid);
    return pid == GetCurrentProcessId();   // DWM accepts these attributes only from the window's own process
}

// Title bar of the active window in the accent colour; text black or white, whichever reads better.
static void SetTitleColors(HWND w, bool accent) {
    DWORD caption = kColorDefault, text = kColorDefault;
    if (accent) {
        caption = ThemeColor(kLooks[g_theme].caption);
        if (caption != kColorDefault) {
            double luma = 0.299 * GetRValue(caption) + 0.587 * GetGValue(caption) + 0.114 * GetBValue(caption);
            text = luma > 150.0 ? RGB(0, 0, 0) : RGB(255, 255, 255);
        }
    }
    DwmSetWindowAttribute(w, kAttrCaptionColor, &caption, sizeof(caption));
    DwmSetWindowAttribute(w, kAttrTextColor, &text, sizeof(text));
}

static void OnForeground(HWND w) {
    if (!g_title) return;
    if (g_accented && g_accented != w && IsWindow(g_accented)) SetTitleColors(g_accented, false);
    g_accented = nullptr;
    if (IsOurTopLevel(w) && ClassifyWindow(w) == Kind::Frame) {
        SetTitleColors(w, true);
        g_accented = w;
    }
}

static void ApplyFlat(HWND w) {
    if (!IsOurTopLevel(w)) return;
    Kind kind = ClassifyWindow(w);
    if (kind == Kind::Ignore) return;
    int corner = kind == Kind::Popup ? kLooks[g_theme].popupCorner : kLooks[g_theme].corner;
    DwmSetWindowAttribute(w, kAttrCornerPreference, &corner, sizeof(corner));
    if (kind == Kind::Frame) {
        int backdrop = kBackdropNone;
        DwmSetWindowAttribute(w, kAttrSystemBackdrop, &backdrop, sizeof(backdrop));
        if (g_border) {
            DWORD border = ThemeColor(kLooks[g_theme].border);
            DwmSetWindowAttribute(w, kAttrBorderColor, &border, sizeof(border));
        }
        if (g_instant) {
            BOOL off = TRUE;   // open/close/minimise without animation
            DwmSetWindowAttribute(w, kAttrTransitionsOff, &off, sizeof(off));
        }
        if (g_title && w == GetForegroundWindow()) {
            SetTitleColors(w, true);
            g_accented = w;
        }
    }
    std::lock_guard<std::mutex> lock(g_lock);
    g_touched.insert(w);
}

// Puts back the Windows defaults on every window we changed (the mod is being turned off).
static void RestoreFlat() {
    std::lock_guard<std::mutex> lock(g_lock);
    for (HWND w : g_touched) {
        if (!IsWindow(w)) continue;
        int corner = kCornerDefault, backdrop = kBackdropAuto;
        DWORD color = kColorDefault;
        BOOL on = FALSE;
        DwmSetWindowAttribute(w, kAttrCornerPreference, &corner, sizeof(corner));
        if (ClassifyWindow(w) == Kind::Frame) {
            DwmSetWindowAttribute(w, kAttrSystemBackdrop, &backdrop, sizeof(backdrop));
            DwmSetWindowAttribute(w, kAttrBorderColor, &color, sizeof(color));
            DwmSetWindowAttribute(w, kAttrTransitionsOff, &on, sizeof(on));
            DwmSetWindowAttribute(w, kAttrCaptionColor, &color, sizeof(color));
            DwmSetWindowAttribute(w, kAttrTextColor, &color, sizeof(color));
        }
    }
    g_touched.clear();
    g_accented = nullptr;
}

static void CALLBACK OnWinEvent(HWINEVENTHOOK, DWORD event, HWND w, LONG obj, LONG child, DWORD, DWORD) {
    if (obj != OBJID_WINDOW || child != CHILDID_SELF) return;
    if (event == EVENT_OBJECT_CREATE || event == EVENT_OBJECT_SHOW) ApplyFlat(w);
    else if (event == EVENT_SYSTEM_FOREGROUND) OnForeground(w);
    else if (event == EVENT_OBJECT_DESTROY) {
        std::lock_guard<std::mutex> lock(g_lock);
        g_touched.erase(w);
        if (g_accented == w) g_accented = nullptr;
    }
}

static constexpr UINT kMsgTheme = WM_APP + 1;

// On the theme thread: the windows belong to the flat-windows thread, so the work is handed to it.
static void OnThemeChanged() {
    if (g_flatThread) PostThreadMessageW(g_flatThreadId, kMsgTheme, 0, 0);
}

static BOOL CALLBACK OnExistingWindow(HWND w, LPARAM) {
    ApplyFlat(w);
    return TRUE;
}

static DWORD WINAPI FlatThread(LPVOID) {
    // Out-of-context hook limited to this process: the callbacks arrive on this thread's queue.
    HWINEVENTHOOK hook = SetWinEventHook(EVENT_OBJECT_CREATE, EVENT_OBJECT_SHOW, nullptr, OnWinEvent,
                                         GetCurrentProcessId(), 0, WINEVENT_OUTOFCONTEXT);
    if (!hook) {
        Wh_Log(L"Finestre piatte: SetWinEventHook non riuscito (%lu)", GetLastError());
        return 0;
    }
    // Foreground changes come from any process (another app taking the focus turns ours back to inactive colours).
    HWINEVENTHOOK fg = g_title ? SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr, OnWinEvent,
                                                 0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNTHREAD)
                               : nullptr;
    EnumWindows(OnExistingWindow, 0);   // windows that were there before the hook
    Wh_Log(L"Finestre piatte attive (bordo=%d, istantanee=%d, titolo=%d, ovunque=%d)", g_border, g_instant, g_title, g_everywhere);
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) {
        if (!m.hwnd && m.message == kMsgTheme) {
            EnumWindows(OnExistingWindow, 0);
            OnForeground(GetForegroundWindow());
            continue;
        }
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    if (fg) UnhookWinEvent(fg);
    UnhookWinEvent(hook);
    return 0;
}

// ---------------- classic context menu and ribbon (File Explorer falls back to them) ----------------

// Windows-internal COM identifiers (facts about the OS, not code).
static constexpr CLSID kXamlIslandViewAdapter = {0x6480100B, 0x5A83, 0x4D1E, {0x9F, 0x69, 0x8A, 0xE5, 0xA8, 0x8E, 0x9A, 0x33}};
static constexpr CLSID kFileExplorerFolderView = {0x2AA9162E, 0xC906, 0x4DD9, {0xAD, 0x0B, 0x3D, 0x24, 0xA8, 0xEE, 0xF5, 0xA0}};
static constexpr CLSID kContextMenuPresenterLegacy = {0x86CA1AA0, 0x34AA, 0x4E8B, {0xA5, 0x09, 0x50, 0xC9, 0x05, 0xBA, 0xE2, 0xA2}};
static constexpr CLSID kContextMenuPresenter = {0x51668040, 0x5E31, 0x4023, {0xBB, 0xE3, 0x14, 0x91, 0x63, 0xBD, 0x80, 0xF1}};
static constexpr GUID kSidContextMenuPresenter = {0xB306C5B1, 0xB4F2, 0x473C, {0xB6, 0xFF, 0x70, 0x1B, 0x24, 0x6C, 0xE2, 0xD2}};
// Accelerator table ExplorerFrame loads for the Windows 11 address bar: with the ribbon it steals Alt+D.
static constexpr UINT kModernNavigationAccelerators = 262;

enum class Caller { Other, Shell32, ExplorerFrame };

// Which module made the call: the refusals apply only to shell32.dll and ExplorerFrame.dll, as in the old DLL.
static Caller CallerOf(void* returnAddress) {
    HMODULE m = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            (LPCWSTR)returnAddress, &m) || !m)
        return Caller::Other;
    if (m == GetModuleHandleW(L"shell32.dll")) return Caller::Shell32;
    if (m == GetModuleHandleW(L"ExplorerFrame.dll")) return Caller::ExplorerFrame;
    return Caller::Other;
}

static bool IsContextMenuPresenter(REFCLSID c) {
    return IsEqualCLSID(c, kContextMenuPresenterLegacy) || IsEqualCLSID(c, kContextMenuPresenter);
}

using CoCreateInstance_t = HRESULT(WINAPI*)(REFCLSID, LPUNKNOWN, DWORD, REFIID, LPVOID*);
using QueryService_t = HRESULT(WINAPI*)(IUnknown*, REFGUID, REFIID, void**);
using LoadAcceleratorsW_t = HACCEL(WINAPI*)(HINSTANCE, LPCWSTR);
static CoCreateInstance_t CoCreateInstance_Original;
static QueryService_t QueryService_Original;
static LoadAcceleratorsW_t LoadAcceleratorsW_Original;

static HRESULT WINAPI CoCreateInstance_Hook(REFCLSID clsid, LPUNKNOWN outer, DWORD ctx, REFIID iid, LPVOID* ppv) {
    // Cheap check first: only the four objects below are ever refused.
    bool menu = g_classicMenu && IsContextMenuPresenter(clsid);
    bool ribbonFrame = g_ribbon && IsEqualCLSID(clsid, kXamlIslandViewAdapter);
    bool ribbonView = g_ribbon && IsEqualCLSID(clsid, kFileExplorerFolderView);
    if (menu || ribbonFrame || ribbonView) {
        Caller who = CallerOf(__builtin_return_address(0));
        if ((menu && who != Caller::Other) || (ribbonFrame && who == Caller::ExplorerFrame) || (ribbonView && who == Caller::Shell32)) {
            if (ppv) *ppv = nullptr;
            return REGDB_E_CLASSNOTREG;   // File Explorer then uses the Windows 10 menu / ribbon
        }
    }
    return CoCreateInstance_Original(clsid, outer, ctx, iid, ppv);
}

static HRESULT WINAPI QueryService_Hook(IUnknown* site, REFGUID service, REFIID iid, void** ppv) {
    if (g_classicMenu && IsEqualGUID(service, kSidContextMenuPresenter) && CallerOf(__builtin_return_address(0)) == Caller::Shell32) {
        if (ppv) *ppv = nullptr;
        return E_FAIL;   // folder view (desktop and folders)
    }
    return QueryService_Original(site, service, iid, ppv);
}

static HACCEL WINAPI LoadAcceleratorsW_Hook(HINSTANCE inst, LPCWSTR table) {
    if (g_ribbon && IS_INTRESOURCE(table) && (UINT)(UINT_PTR)table == kModernNavigationAccelerators &&
        CallerOf(__builtin_return_address(0)) == Caller::ExplorerFrame)
        return nullptr;
    return LoadAcceleratorsW_Original(inst, table);
}

static bool HookExport(const wchar_t* dll, const char* name, void* hook, void** original) {
    HMODULE m = GetModuleHandleW(dll);
    if (!m) m = LoadLibraryExW(dll, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    void* target = m ? (void*)GetProcAddress(m, name) : nullptr;
    if (!target || !Wh_SetFunctionHook(target, hook, original)) {
        Wh_Log(L"Menu: aggancio di %S non riuscito", name);
        return false;
    }
    return true;
}

// ---------------- mod callbacks ----------------

BOOL Init() {
    LoadSettings();
    if (g_classicMenu || g_ribbon) {
        HookExport(L"combase.dll", "CoCreateInstance", (void*)CoCreateInstance_Hook, (void**)&CoCreateInstance_Original);
        if (g_classicMenu) HookExport(L"shcore.dll", "IUnknown_QueryService", (void*)QueryService_Hook, (void**)&QueryService_Original);
        if (g_ribbon) HookExport(L"user32.dll", "LoadAcceleratorsW", (void*)LoadAcceleratorsW_Hook, (void**)&LoadAcceleratorsW_Original);
        Wh_Log(L"Menu classico=%d, barra multifunzione=%d", g_classicMenu, g_ribbon);
    }
    if (g_flat) {
        g_flatThread = CreateThread(nullptr, 0, FlatThread, nullptr, 0, &g_flatThreadId);
        if (!g_flatThread) Wh_Log(L"Finestre piatte: thread non avviato (%lu)", GetLastError());
        StartThemeWatch();
    }
    return TRUE;
}

void Uninit() {
    StopThemeWatch();
    if (g_flatThread) {
        PostThreadMessageW(g_flatThreadId, WM_QUIT, 0, 0);
        WaitForSingleObject(g_flatThread, 5000);
        CloseHandle(g_flatThread);
        g_flatThread = nullptr;
    }
    RestoreFlat();
}
}  // namespace Menu

namespace Spazio {
// How it works: one thread of ours listens to window events and measures the drives. The small window is created on the
// thread of the File Explorer window it sits in: it moves and closes with it, and asks it there which folder is shown.
// It never takes the mouse or the focus.

static constexpr wchar_t kClass[] = L"OGD.SpazioDisco";
static constexpr UINT kMsgSpace = WM_APP + 1;    // wParam: free bytes; lParam: total bytes, drive letter in the top byte
static constexpr UINT kMsgHide = WM_APP + 2;
static constexpr UINT kMsgLayout = WM_APP + 3;
static constexpr UINT kMsgDestroy = WM_APP + 4;
static constexpr UINT kMsgFolder = WM_APP + 5;   // answers the drive letter of the folder shown, 0 = none
static constexpr ULONGLONG kBytes = (1ULL << 56) - 1;

static bool g_text = true;
static HMODULE g_module = nullptr;
static HANDLE g_thread = nullptr;
static DWORD g_threadId = 0;
static std::atomic<bool> g_stop{false};
static ULONG_PTR g_gdiplus = 0;

// ---------------- the small window (on the thread of its File Explorer window) ----------------

struct Space {
    wchar_t letter = 0;   // 0 = nothing to show
    ULONGLONG free = 0, total = 0;
    // What is on screen now: nothing is drawn twice.
    std::wstring drawn;
    RECT at{};
};

static bool IsClass(HWND w, const wchar_t* name) {
    wchar_t c[64] = {};
    return GetClassNameW(w, c, (int)std::size(c)) && wcscmp(c, name) == 0;
}

// Same thresholds and colours as the bars on the drive icons.
static Color UsedColor(ULONGLONG free, ULONGLONG total) {
    if (free < total / 10) return Color(0xDA, 0x26, 0x26);
    int pct = (int)((total - free) * 100 / total);
    if (pct < 30) return Color(0x3B, 0xAA, 0x4A);
    if (pct < 50) return Color(0x26, 0xA0, 0xDA);
    if (pct < 65) return Color(0xF0, 0xC4, 0x1B);
    if (pct < 80) return Color(0xD9, 0x96, 0x00);
    return Color(0xE8, 0x5A, 0x24);
}

static bool Italian() { return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_ITALIAN; }

// "221 GB", "1,9 TB", "8,4 GB".
static std::wstring Amount(ULONGLONG bytes, const wchar_t** unit) {
    double v = bytes / 1073741824.0;
    *unit = L"GB";
    if (v >= 1000) { v /= 1024; *unit = L"TB"; }
    wchar_t s[32];
    swprintf_s(s, v < 10 ? L"%.1f" : L"%.0f", v);
    if (Italian()) for (wchar_t* c = s; *c; c++) if (*c == L'.') *c = L',';
    return s;
}

static std::wstring SpaceText(const Space& s) {
    const wchar_t *uf, *ut;
    std::wstring f = Amount(s.free, &uf), t = Amount(s.total, &ut);
    std::wstring out = std::wstring(1, s.letter) + L": " + f + L" " + uf + (Italian() ? L" liberi di " : L" free of ") + t;
    if (wcscmp(uf, ut) != 0) out += std::wstring(L" ") + ut;
    return out;
}

static bool DarkApps() {
    DWORD light = 1, size = sizeof(light);
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme",
                 RRF_RT_REG_DWORD, nullptr, &light, &size);
    return light == 0;
}

// The free row at the bottom of the folder window: under all the panes. False if the status bar is hidden.
static bool StatusRow(HWND host, HWND self, UINT dpi, RECT* row) {
    RECT rc;
    GetClientRect(host, &rc);
    LONG bottom = 0;
    for (HWND c = GetWindow(host, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT)) {
        if (c == self || !IsWindowVisible(c)) continue;
        RECT r;
        GetWindowRect(c, &r);
        MapWindowPoints(nullptr, host, (POINT*)&r, 2);
        if (r.right > r.left && r.bottom > bottom) bottom = r.bottom;
    }
    LONG height = rc.bottom - bottom;
    if (bottom <= 0 || height < MulDiv(16, dpi, 96) || height > MulDiv(48, dpi, 96)) return false;
    *row = {0, bottom, rc.right, rc.bottom};
    return true;
}

static void Hide(HWND w, Space* s) {
    s->drawn.clear();
    if (IsWindowVisible(w)) ShowWindow(w, SW_HIDE);
}

static void Layout(HWND w, Space* s) {
    HWND host = GetParent(w);
    UINT dpi = GetDpiForWindow(host);
    auto px = [dpi](int v) { return MulDiv(v, dpi, 96); };
    RECT row;
    if (!s->letter || !s->total || !StatusRow(host, w, dpi, &row)) { Hide(w, s); return; }

    std::wstring text = SpaceText(*s);
    NONCLIENTMETRICSW ncm = {sizeof(ncm)};
    SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0, dpi);
    HDC screen = GetDC(nullptr);
    HDC dc = CreateCompatibleDC(screen);
    int bar = px(90), textW = 0, height = row.bottom - row.top;
    {
        Graphics g(dc);
        Font font(dc, &ncm.lfStatusFont);
        RectF box;
        g.MeasureString(text.c_str(), -1, &font, PointF(0, 0), StringFormat::GenericTypographic(), &box);
        textW = (int)box.Width + px(10);
    }
    // Left: the item count and the selection; right: the two view buttons.
    int right = row.right - px(62), room = right - px(330);
    bool withText = g_text && room >= textW + bar;
    int width = withText ? textW + bar : bar;
    if (room < bar) {
        DeleteDC(dc);
        ReleaseDC(nullptr, screen);
        Hide(w, s);
        return;
    }
    RECT at = {right - width, row.top, right, row.bottom};
    HIGHCONTRASTW hc = {sizeof(hc)};
    bool contrast = SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(hc), &hc, 0) && (hc.dwFlags & HCF_HIGHCONTRASTON);
    bool dark = DarkApps();
    int fill = (int)((bar - 2) * (double)(s->total - s->free) / s->total + 0.5);
    std::wstring key = text + L"|" + std::to_wstring(fill) + (withText ? L"t" : L"b") + (contrast ? L"c" : dark ? L"d" : L"l") + std::to_wstring(dpi);
    bool same = key == s->drawn && EqualRect(&at, &s->at) && IsWindowVisible(w);
    if (!same) {
        BITMAPINFO bi = {};
        bi.bmiHeader = {sizeof(BITMAPINFOHEADER), width, -height, 1, 32, BI_RGB};
        void* bits = nullptr;
        HBITMAP bmp = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (bmp) {
            HGDIOBJ old = SelectObject(dc, bmp);
            {
                Bitmap image(width, height, width * 4, PixelFormat32bppPARGB, (BYTE*)bits);
                Graphics g(&image);
                g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
                if (withText) {
                    Color ink = dark ? Color(0xFF, 0xFF, 0xFF) : Color(0x1A, 0x1A, 0x1A);
                    if (contrast) ink.SetFromCOLORREF(GetSysColor(COLOR_WINDOWTEXT));
                    SolidBrush brush(ink);
                    Font font(dc, &ncm.lfStatusFont);
                    StringFormat format(StringFormat::GenericTypographic());
                    format.SetLineAlignment(StringAlignmentCenter);
                    format.SetFormatFlags(StringFormatFlagsNoWrap);
                    g.DrawString(text.c_str(), -1, &font, RectF(0, 0, (REAL)textW, (REAL)height), &format, &brush);
                }
                int bh = px(10), x = width - bar, y = (height - bh) / 2;
                SolidBrush edge(Color(0x8C, 0x8C, 0x8C)), track(Color(0xE6, 0xE6, 0xE6)), used(UsedColor(s->free, s->total));
                g.FillRectangle(&edge, x, y, bar, bh);
                g.FillRectangle(&track, x + 1, y + 1, bar - 2, bh - 2);
                g.FillRectangle(&used, x + 1, y + 1, std::max(1, fill), bh - 2);
            }
            GdiFlush();
            SetWindowPos(w, HWND_TOP, at.left, at.top, width, height, SWP_NOACTIVATE);
            SIZE size = {width, height};
            POINT zero = {};
            BLENDFUNCTION blend = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
            if (UpdateLayeredWindow(w, screen, nullptr, &size, dc, &zero, 0, &blend, ULW_ALPHA)) {
                s->drawn = key;
                s->at = at;
                SetWindowTextW(w, text.c_str());   // read by screen readers
                ShowWindow(w, SW_SHOWNOACTIVATE);
            }
            SelectObject(dc, old);
            DeleteObject(bmp);
        }
    }
    DeleteDC(dc);
    ReleaseDC(nullptr, screen);
}

// The drive of the folder shown in the tab the window sits in. 0 for This PC, Recycle Bin, libraries, \\server.
static wchar_t FolderDrive(HWND w) {
    HWND tab = GetParent(w);
    while (tab && !IsClass(tab, L"ShellTabWindowClass")) tab = GetAncestor(tab, GA_PARENT);
    // The tab gives its IShellBrowser to its own thread (WM_USER + 7, the same since Windows 95); it is not ours to release.
    IShellBrowser* browser = tab ? (IShellBrowser*)SendMessageW(tab, WM_USER + 7, 0, 0) : nullptr;
    IShellView* view = nullptr;
    if (!browser || FAILED(browser->QueryActiveShellView(&view)) || !view) return 0;
    wchar_t letter = 0;
    IFolderView* folderView = nullptr;
    IPersistFolder2* folder = nullptr;
    PIDLIST_ABSOLUTE pidl = nullptr;
    wchar_t path[MAX_PATH] = {};
    if (SUCCEEDED(view->QueryInterface(IID_PPV_ARGS(&folderView))) && SUCCEEDED(folderView->GetFolder(IID_PPV_ARGS(&folder))) &&
        SUCCEEDED(folder->GetCurFolder(&pidl)) && pidl) {
        PWSTR name = nullptr;   // no length limit, unlike SHGetPathFromIDList
        if (SUCCEEDED(SHGetNameFromIDList(pidl, SIGDN_FILESYSPATH, &name)) && name) {
            wcsncpy_s(path, name, 4);
            CoTaskMemFree(name);
        }
        CoTaskMemFree(pidl);
    }
    if (folder) folder->Release();
    if (folderView) folderView->Release();
    view->Release();
    if (path[0] && path[1] == L':') letter = towupper(path[0]);
    return letter >= L'A' && letter <= L'Z' ? letter : 0;
}

static LRESULT CALLBACK SpaceProc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    Space* s = (Space*)GetWindowLongPtrW(w, GWLP_USERDATA);
    switch (msg) {
        case WM_NCCREATE:
            SetWindowLongPtrW(w, GWLP_USERDATA, (LONG_PTR) new Space);
            break;
        case WM_NCDESTROY:
            SetWindowLongPtrW(w, GWLP_USERDATA, 0);
            delete s;
            break;
        case WM_NCHITTEST: return HTTRANSPARENT;
        case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
        case WM_ERASEBKGND: return 1;
        case kMsgSpace:
            if (s) {
                s->letter = (wchar_t)((ULONGLONG)lp >> 56);
                s->free = wp;
                s->total = (ULONGLONG)lp & kBytes;
                Layout(w, s);
            }
            return 0;
        case kMsgHide:
            if (s) { s->letter = 0; Hide(w, s); }
            return 0;
        case kMsgLayout:
            if (s) Layout(w, s);
            return 0;
        case kMsgFolder: return FolderDrive(w);
        case kMsgDestroy:
            DestroyWindow(w);
            return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}

// Creates the small window on the thread that owns host: a hook on that thread only, for one message.
static UINT g_createMsg = 0;
static LRESULT CALLBACK CreateHook(int code, WPARAM wp, LPARAM lp) {
    if (code == HC_ACTION) {
        const CWPSTRUCT* c = (const CWPSTRUCT*)lp;
        if (c->message == g_createMsg && c->wParam == (WPARAM)g_module && !FindWindowExW(c->hwnd, nullptr, kClass, nullptr))
            CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_NOPARENTNOTIFY, kClass, L"",
                            WS_CHILD | WS_CLIPSIBLINGS, 0, 0, 1, 1, c->hwnd, nullptr, g_module, nullptr);
    }
    return CallNextHookEx(nullptr, code, wp, lp);
}
static HWND CreateIn(HWND host) {
    DWORD tid = GetWindowThreadProcessId(host, nullptr);
    HHOOK hook = tid ? SetWindowsHookExW(WH_CALLWNDPROC, CreateHook, nullptr, tid) : nullptr;
    if (!hook) return nullptr;
    SendMessageTimeoutW(host, g_createMsg, (WPARAM)g_module, 0, SMTO_ABORTIFHUNG, 2000, nullptr);
    UnhookWindowsHookEx(hook);
    return FindWindowExW(host, nullptr, kClass, nullptr);
}

// ---------------- our thread: which folder, how much space ----------------

static std::map<HWND, HWND> g_made;   // folder window (DirectUIHWND) -> ours; used by our thread only
static UINT_PTR g_soon = 0, g_layoutSoon = 0, g_every = 0;

static bool Ours(HWND w) {
    DWORD pid = 0;
    GetWindowThreadProcessId(w, &pid);
    return pid == GetCurrentProcessId();
}
static void ShowIn(HWND tab) {
    HWND view = FindWindowExW(tab, nullptr, L"DUIViewWndClassName", nullptr);
    HWND host = view ? FindWindowExW(view, nullptr, L"DirectUIHWND", nullptr) : nullptr;
    if (!host) return;
    auto it = g_made.find(host);
    HWND mine = it != g_made.end() && GetParent(it->second) == host ? it->second : nullptr;
    if (!mine) {
        mine = CreateIn(host);
        if (!mine) return;
        g_made[host] = mine;
    }
    DWORD_PTR letter = 0;
    if (!SendMessageTimeoutW(mine, kMsgFolder, 0, 0, SMTO_ABORTIFHUNG, 2000, &letter)) return;   // busy: next time
    ULARGE_INTEGER avail = {}, total = {};
    wchar_t root[] = {(wchar_t)letter, L':', L'\\', 0};
    if (!letter || !GetDiskFreeSpaceExW(root, &avail, &total, nullptr) || !total.QuadPart || total.QuadPart > kBytes)
        PostMessageW(mine, kMsgHide, 0, 0);
    else
        PostMessageW(mine, kMsgSpace, (WPARAM)std::min(avail.QuadPart, total.QuadPart), (LPARAM)(total.QuadPart | ((ULONGLONG)letter << 56)));
}

static BOOL CALLBACK FindFolderWindows(HWND w, LPARAM list) {
    if (IsWindowVisible(w) && Ours(w) && IsClass(w, L"CabinetWClass")) ((std::vector<HWND>*)list)->push_back(w);
    return TRUE;
}

static void Refresh() {
    for (auto it = g_made.begin(); it != g_made.end();) it = IsWindow(it->second) ? std::next(it) : g_made.erase(it);
    std::vector<HWND> windows;
    EnumWindows(FindFolderWindows, (LPARAM)&windows);
    if (windows.empty()) {
        if (g_every) { KillTimer(nullptr, g_every); g_every = 0; }
        return;
    }
    if (!g_every) g_every = SetTimer(nullptr, 0, 10000, nullptr);
    for (HWND w : windows)   // every tab is a child window; only the one in front is visible
        for (HWND tab = nullptr; !g_stop && (tab = FindWindowExW(w, tab, L"ShellTabWindowClass", nullptr));)
            if (IsWindowVisible(tab)) ShowIn(tab);
}

static void CALLBACK OnEvent(HWINEVENTHOOK, DWORD event, HWND w, LONG obj, LONG child, DWORD, DWORD) {
    if (obj != OBJID_WINDOW || child != CHILDID_SELF || !w) return;
    if (event == EVENT_OBJECT_LOCATIONCHANGE) {
        if (!g_layoutSoon && !g_made.empty() && (IsClass(w, L"DirectUIHWND") || IsClass(w, L"SHELLDLL_DefView") || IsClass(w, L"ShellTabWindowClass")))
            g_layoutSoon = SetTimer(nullptr, 0, 10, nullptr);
        return;
    }
    // A new folder or tab changes the title of the window; a new tab shows a new view.
    if ((event == EVENT_OBJECT_NAMECHANGE && IsClass(w, L"CabinetWClass")) ||
        (event == EVENT_OBJECT_SHOW && (IsClass(w, L"SHELLDLL_DefView") || IsClass(w, L"CabinetWClass")))) {
        if (g_soon) KillTimer(nullptr, g_soon);
        g_soon = SetTimer(nullptr, 0, 200, nullptr);
    }
}

static DWORD WINAPI SpaceThread(LPVOID) {
    DWORD pid = GetCurrentProcessId();
    HWINEVENTHOOK shown = SetWinEventHook(EVENT_OBJECT_SHOW, EVENT_OBJECT_SHOW, nullptr, OnEvent, pid, 0, WINEVENT_OUTOFCONTEXT);
    HWINEVENTHOOK moved = SetWinEventHook(EVENT_OBJECT_LOCATIONCHANGE, EVENT_OBJECT_NAMECHANGE, nullptr, OnEvent, pid, 0, WINEVENT_OUTOFCONTEXT);
    g_soon = SetTimer(nullptr, 0, 200, nullptr);
    MSG m;
    while (!g_stop && GetMessageW(&m, nullptr, 0, 0) > 0) {
        if (!m.hwnd && m.message == WM_TIMER) {
            if (m.wParam == g_layoutSoon) {
                KillTimer(nullptr, g_layoutSoon);
                g_layoutSoon = 0;
                for (auto& p : g_made) PostMessageW(p.second, kMsgLayout, 0, 0);
            } else if (m.wParam == g_soon || m.wParam == g_every) {
                if (g_soon) { KillTimer(nullptr, g_soon); g_soon = 0; }
                Refresh();
            }
            continue;
        }
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    if (shown) UnhookWinEvent(shown);
    if (moved) UnhookWinEvent(moved);
    // Every window of ours goes before the code does.
    for (auto& p : g_made)
        if (IsWindow(p.second)) SendMessageW(p.second, kMsgDestroy, 0, 0);
    g_made.clear();
    return 0;
}

// ---------------- mod callbacks ----------------

BOOL Init() {
    g_text = Wh_GetIntSetting(L"spazio.testo") != 0;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)SpaceProc, &g_module);
    g_createMsg = RegisterWindowMessageW(L"OGD.SpazioDisco.Crea");
    WNDCLASSW wc = {};
    wc.lpfnWndProc = SpaceProc;
    wc.hInstance = g_module;
    wc.lpszClassName = kClass;
    if (!RegisterClassW(&wc)) {
        Wh_Log(L"Spazio: classe non registrata (%lu)", GetLastError());
        return FALSE;
    }
    GdiplusStartupInput input;
    if (GdiplusStartup(&g_gdiplus, &input, nullptr) != Ok) {
        UnregisterClassW(kClass, g_module);
        return FALSE;
    }
    g_stop = false;
    g_thread = CreateThread(nullptr, 0, SpaceThread, nullptr, 0, &g_threadId);
    if (!g_thread) {
        GdiplusShutdown(g_gdiplus);
        UnregisterClassW(kClass, g_module);
        return FALSE;
    }
    Wh_Log(L"Spazio del disco nelle cartelle: attivo");
    return TRUE;
}

void Uninit() {
    if (!g_thread) return;
    g_stop = true;
    // The thread must really end before the code is unloaded: a disk that does not answer is not
    // waited for.
    do {
        PostThreadMessageW(g_threadId, WM_NULL, 0, 0);
        CancelSynchronousIo(g_thread);
    } while (WaitForSingleObject(g_thread, 200) == WAIT_TIMEOUT);
    CloseHandle(g_thread);
    g_thread = nullptr;
    GdiplusShutdown(g_gdiplus);
    UnregisterClassW(kClass, g_module);
}
}  // namespace Spazio

// ---------------- dispatcher ----------------

static bool g_running[8];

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
        if (On(L"finestre")) {
            if (Finestre::Init()) g_running[0] = true;
            else Wh_Log(L"Finestre: non avviata");
        }
    } else if (IsProcess(L"explorer.exe")) {
        if (On(L"dischi")) {
            if (Dischi::Init()) g_running[1] = true;
            else Wh_Log(L"Dischi: non avviata");
        }
        if (On(L"barra")) {
            if (Barra::Init()) g_running[2] = true;
            else Wh_Log(L"Barra: non avviata");
        }
        if (On(L"desktop")) {
            if (Desktop::Init()) g_running[3] = true;
            else Wh_Log(L"Desktop: non avviata");
        }
        if (On(L"volume")) {
            if (Volume::Init()) g_running[4] = true;
            else Wh_Log(L"Volume: non avviata");
        }
        if (On(L"stile")) {
            if (Stile::Init()) g_running[5] = true;
            else Wh_Log(L"Stile: non avviata");
        }
        if (On(L"menu")) {
            if (Menu::Init()) g_running[6] = true;
            else Wh_Log(L"Menu: non avviata");
        }
        if (On(L"spazio")) {
            if (Spazio::Init()) g_running[7] = true;
            else Wh_Log(L"Spazio: non avviata");
        }
    }
    return TRUE;
}

void Wh_ModAfterInit() {
    if (g_running[0]) Finestre::AfterInit();
}

// Any change (a switch or an option) reloads the mod, so the parts start and stop cleanly.
BOOL Wh_ModSettingsChanged(BOOL* bReload) {
    *bReload = TRUE;
    return TRUE;
}

void Wh_ModUninit() {
    if (g_running[7]) Spazio::Uninit();
    if (g_running[6]) Menu::Uninit();
    if (g_running[5]) Stile::Uninit();
    if (g_running[4]) Volume::Uninit();
    if (g_running[3]) Desktop::Uninit();
    if (g_running[2]) Barra::Uninit();
    if (g_running[0]) Finestre::Uninit();
}
