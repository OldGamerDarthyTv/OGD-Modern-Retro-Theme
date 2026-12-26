# OGD Modern Retro Theme 2.0.1.3 DEV - 25/12/2026

I mod Windhawk OGD passano a `2.0.1.3-dev`.

## Novità
- **Spazio del disco nelle cartelle**: in ogni finestra di Esplora file, in basso a destra, "C: 221 GB liberi di 462" e una barretta con gli stessi colori delle icone dei dischi. Cambia con il disco e con la scheda. Finestra stretta: resta la barretta, poi niente. Non compare in Questo PC, Cestino, raccolte e percorsi di rete senza lettera. Ha il suo interruttore nell'app, sotto la voce Windhawk, ed è una parte a sé del mod (`Windhawk/mods/ogd-spazio.wh.cpp`): non modifica funzioni di Esplora file.

## Sicurezza
- `C:\ProgramData\OGD\RetroShell` è scrivibile solo dagli amministratori: prima un account normale poteva lasciarci un backup falso, che "Ripristina" avrebbe applicato come amministratore.
- Il ripristino del Debloater accetta solo backup in quella cartella e solo voci del catalogo; quello di Windhawk solo le chiavi che salva lui.
- Barre dischi e OGD Start: come amministratore si avvia solo il programma in `Program Files`, mai la copia nel profilo.

## Correzioni
- **Ripristino del Debloater**: ogni voce viene rimessa per conto suo; quelle non riuscite restano nel backup e si può riprovare. Il backup intero resta in `.completo`.
- **"Fatto" solo se è vero**: Applica e Rimuovi tutto dicono quali moduli hanno dato errore; un controllo non riuscito non mostra più il risultato della volta prima.
- **Icone dei dischi**: si ridisegnano quando cambia un punto della barra o almeno 1 GB, non a ogni 0,1 GB (le variazioni piccole al massimo ogni mezz'ora). Le icone originali non rimesse restano registrate.
- **Limiti di PowerShell**: l'app non li tocca più. Se una versione precedente li ha lasciati tolti, li rimette all'apertura.
- **Chiusura durante un lavoro**: l'app chiede conferma; se chiudi lo stesso, il lavoro arriva in fondo.
- **PowerShell 7 che non parte** (per esempio impostata su "esegui come amministratore"): `COMPILA-TUTTO.cmd` e il motore ne usano un'altra.
- **ExplorerPatcher** installato viene segnalato nello stato: lavora sulla stessa barra e sulle stesse finestre.
- **Prestazioni**: un valore già migliore del profilo conta come a posto.
- **Tasto Windows dopo Win+L**: la prima pressione apre OGD Start.
- **Registro del Debloater**: al massimo 1 MB, più il precedente.
- **Proprietà dei dischi**: due finestre aperte insieme non si scambiano più il colore della legenda.

## Strumenti
- `Imposta-Versione` e `Unisci-Mod` ora sono in Node (`.mjs`): Python non serve più. Il testo fisso del mod è in `Tools/Windhawk/ogd-completo.modello.cpp`.

## Limiti
- La causa dei blocchi di Esplora risorse del 20-23/12 non è ancora nota.
- L'indicatore è stato provato in una finestra di Esplora file separata (dischi, pagine, larghezze, 15 accensioni e spegnimenti), non ancora dentro Windhawk.
