# OGD Modern Retro Theme 2.0.1.11 DEV

## Corretto
- **Blocchi di Esplora risorse**: corrette due cause riprodotte in prova (`0xc000027b` e `0xc0000005`).
- **Un solo `OGD-Start.exe`**: menu Start e barre dei dischi erano due copie, con due voci all'avvio di Windows. Ora sono un programma solo, e il setup toglie da solo la copia vecchia e la sua voce.
- **Icone dei programmi**: i tipi di file aperti da WinRAR, WinMerge e altri tengono l'icona del loro programma.
- **Icona del volume** piu grande.
- **Suoni di Windows**: se li hai spenti o cambiati, applicare il tema non li riaccende piu.
- **Limiti di PowerShell**: l'app rilegge il valore e dice l'esito vero, invece di scrivere insieme "errore" e "ripristinati".

## PC legacy (hardware lento)
- **Guardiano delle icone**: ogni ora invece di ogni 15 minuti, e finisce subito se niente e cambiato.
- **App piu rapida ad aprirsi**: lo stato compare prima, il controllo delle icone viene dopo.
- **Velocizza Esplora file**: pulsante a parte, con il salvataggio delle viste originali.
- **PC legacy**: una spunta che aggiorna le barre dei dischi ogni 10 minuti e controlla le icone solo all'accesso.
- **Orologio sul desktop con CPU e RAM**: resta acceso. Misurato: 0,07% di un core.
- **Report**: processore, RAM, tipo di disco e durata di ogni passaggio. Nessun nome del PC o dell'utente.

## OGD Start
- **Ricerca**: migliore corrispondenza in cima, filtri Tutto / App / Impostazioni / Documenti, le impostazioni classiche di Windows con le loro parole chiave, i primi livelli di tutti i dischi fissi, percorsi e comandi come in Esegui.
- **Clic destro sui programmi**: Disinstalla, Impostazioni app, file recenti. **Sui file trovati**: Apri percorso, Copia percorso.
- **Aggiungi app** in ogni sezione: spunti cosa mostrare e cosa togliere.
- **Cerca client giochi**, nella sezione Giochi: trova Steam, Battle.net, GOG, Epic, EA, Ubisoft e altri e li mette nella sezione nuova **Client giochi**.

## Volume
- **Clic destro** sull'icona: Audio muto, Impostazioni audio classiche, Impostazioni audio moderne, Mixer volume. Il clic con la rotellina toglie e rimette l'audio.

## Setup
- Toglie la versione vecchia e, se lo trova, anche OGD RetroShell, pure quando e rimasto accanto alla versione nuova. Impostazioni, sfondi, report e salvataggi restano.

## Limiti
- "Aggiungi alla barra delle applicazioni" non c'e: Windows 11 non lo permette ai programmi esterni.

## Da provare su un PC vero
- Windows 11 26H2, un PC legacy, i client di giochi installati, il menu del volume.
