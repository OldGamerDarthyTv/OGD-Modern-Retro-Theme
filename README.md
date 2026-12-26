# OGD Modern Retro Theme

[![Verifica OGD Modern Retro Theme](https://github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme/actions/workflows/verifica.yml/badge.svg)](https://github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme/actions/workflows/verifica.yml)

**Windows 11 piatto, leggero e veloce come Windows 10 - senza spostare niente.**
*Windows 11 flat, light and fast like Windows 10 - without moving anything.*

Creato da **Luigi Sestili Spurio - #OGD Productions** (OldGamerDarthy) · [oldgamerdarthytv.github.io](https://oldgamerdarthytv.github.io)

> 🚧 **Questa è la DEV (2.0.1.10)**, la versione in lavorazione. Cambia di continuo e può avere errori: **sconsigliata a chi non è esperto**.
>
> ✅ **Vuoi provare l'app? Usa la BETA pubblica**, in [Releases](https://github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme/releases).
>
> *This is the DEV version: work in progress, not recommended for beginners. To try the app, use the public BETA in Releases.*
>
> ⚠️ Anche la BETA è provata solo in parte. Leggi [LEGGIMI-PRIMA.txt](LEGGIMI-PRIMA.txt) ([README-FIRST.txt](README-FIRST.txt) in English) prima di usarlo: il programma lo mostra al primo avvio e non parte se non lo accetti.

## Perché ha cambiato nome

**OGD Modern Retro Theme è il nuovo nome di OGD RetroShell**, dalla 2.0.0.8. È la stessa app, dello stesso autore. Il nome cambia per due motivi:

1. **È cambiata quasi tutta.** App unica, OGD Start, barre dei dischi, icone e sfondi #OGD: non è più la piccola patch di partenza.
2. **Lo sviluppo si è spostato su [Windhawk](https://windhawk.net).** RetroShell lavorava con una DLL dentro la cartella di Windows (una *shell*). Ora finestre, menu e barra li cambia il mod **OGD Modern Retro Theme**, che non mette file dentro Windows e si spegne con un interruttore. La vecchia DLL resta solo come scelta facoltativa.

Chi ha già OGD RetroShell installa il nuovo setup sopra: le impostazioni e i salvataggi per tornare indietro restano. La cartella del programma prende il nome nuovo; quelle dei dati tengono il vecchio, apposta.

*OGD Modern Retro Theme is the new name of OGD RetroShell (since 2.0.0.8). Same app, same author. The name changed because almost everything in it changed, and because development moved from a DLL inside the Windows folder to a Windhawk mod. Install the new setup over the old app: your settings and undo data are kept, the program folder gets the new name, the data folders keep the old one.*

## Cosa fa

Menu, Start, barra delle applicazioni e opzioni restano quelli di Windows 11. Cambia solo l'aspetto e il peso:

- **Aspetto piatto e veloce** (chiaro o scuro): niente trasparenze Mica/Acrylic, ombre e animazioni superflue.
- **Quattro temi a scelta: Windows 10, 8, 7 e XP** (barra, pulsante Start, finestre e OGD Start), con cambio rapido; icone, sfondo e menu si scelgono a parte. Serve Windhawk (1.7.3 o 2.0), installato solo se lo vuoi. *Four themes: Windows 10, 8, 7 and XP, switched on the fly.*
- **Temi "Piatto"** con il blu di Windows 10 e sfondi originali #OGD (Onde, Aurora, Orizzonte).
- **Esplora file più veloce**: viste delle cartelle azzerate (con backup) e cache delle icone ricostruita.
- **Icone** stile Windows 10 modernizzato, anche in tutto il sistema (tipi di file, Pannello di controllo, unita), stile Moderne o Light.
- **Extra**: menu contestuale classico, profilo Prestazioni (widget, Copilot, Recall), disinstallazione vera di Widget e Recall.
- **OGD Themes Pack**: 8 temi extra (Onde, Aurora, Orizzonte, Prisma, chiari e scuri) con sfondi 4K.
- Interfaccia in **italiano o inglese**, tema **chiaro o scuro**.
- **Compatibile con UltraUXThemePatcher**: uno stile di terze parti attivo viene mantenuto e i suoi colori non vengono coperti.
- **Livello DLL** facoltativo (`C:\Windows\dxgi.dll`): finestre di Esplora file, dialoghi e menu squadrati e senza Mica.

Tutto è **reversibile**: punto di ripristino verificato prima di ogni modifica, stato originale salvato, pulsante **Rimuovi tutto**.

## Come si usa

1. Installa con il setup `OGD-Modern-Retro-Theme-Setup-<versione>.exe` (da **Releases**, o creato con `COMPILA-TUTTO.cmd`): va in `C:\Program Files\OGD PRODUCTIONS\OGD Modern Retro Theme`. Se trova una versione precedente la toglie prima.
2. Apri **OGD Modern Retro Theme** dal menu Start: un'unica app (interfaccia Electron, motore C# .NET 11) con Home, Patch, Retro Debloater, Ripristino e Impostazioni.
3. Accetta il Leggimi, scegli cosa applicare nella pagina **Patch**, premi **Applica**. Per tornare come prima: **Rimuovi tutto**, o disinstalla (chiede se annullare anche le modifiche).

## Compilare

Requisiti: .NET 11 SDK, Node.js LTS, Inno Setup 7; per la DLL Visual Studio con "Sviluppo di applicazioni desktop C++". La versione si cambia in un solo posto: il file `VERSIONE`.
`COMPILA-TUTTO.cmd` (cartella principale) compila tutto con un doppio clic: DLL (con **firma** se c'è un certificato, vedi [Shell/FIRMA-LEGGIMI.txt](Shell/FIRMA-LEGGIMI.txt)), OGD Start, motore C#, interfaccia #OGD, setup e cartella di rilascio.

## Struttura

| Cartella | Contenuto |
|---|---|
| `App/` | l'app unica (Electron): Home, Patch, Retro Debloater, Ripristino, Impostazioni |
| `Engine/` | motore C# .NET 11 che guida i moduli e il Retro Debloater |
| `Patch/` | moduli PowerShell (fanno il lavoro, comandati dal motore) |
| `Patch/Assets/OGD-Wallpapers/` | sfondi originali #OGD e generatore |
| `Patch/Assets/Win10Modern/` | 64 icone stile Windows 10 modernizzato, set v2 di #OGD Productions (7 con il marchio OGD, installate solo su richiesta) |
| `Shell/` | sorgenti C++ del livello DLL (proxy `dxgi.dll`) |
| `Tools/` | cartella condivisa con le macchine virtuali di prova |
| `Docs/` | changelog di ogni versione |

## Verifica automatica

A ogni modifica un server Windows di GitHub controlla la sintassi di tutti gli script (PowerShell 5.1 e 7), compila la DLL con MSVC e prova davvero i moduli (Applica e Ripristina) controllando il registro. Dettagli in `Tools/CI`.

## Licenza

**GPL-3.0-or-later** - vedi [LICENSE](LICENSE). Fornito "così com'è", senza garanzie.
ExplorerPatcher (valinet, GPL-2.0) è stato studiato come riferimento: nessun codice copiato.
Windows, Windows 10 e Windows 11 sono marchi di Microsoft Corporation. Progetto indipendente, non affiliato a Microsoft. Gli asset di Windows 10 non sono inclusi in questo repository.

---

© 2026 #OGD Productions - Luigi Sestili Spurio
