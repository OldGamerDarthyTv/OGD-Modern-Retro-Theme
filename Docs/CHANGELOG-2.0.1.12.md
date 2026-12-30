# OGD Modern Retro Theme 2.0.1.12 DEV

## Retro Debloater: pulizia dei file temporanei
Tre voci nuove nel passo "Modifiche a Windows", scheda **Pulizia file temporanei**:
- **File temporanei dei programmi**: `AppData\Local\Temp`.
- **File temporanei di Windows**: `Windows\Temp`.
- **Segnalazioni di errore vecchie**: i rapporti sugli errori dei programmi.

A fine lavoro l'app dice quanto spazio ha liberato e quanti elementi ha lasciato.

## Password e browser
- La pulizia legge solo quelle cartelle: i profili di Chrome, Edge, Brave, Firefox, Opera e degli altri browser stanno altrove e non vengono aperti.
- Se in una cartella temporanea c'e comunque un profilo di browser, un file di password o un archivio come KeePass (browser portatili, copie), quella cartella resta tutta.
- La cache dei browser non viene pulita, per scelta.

## Altre protezioni
- Resta tutto cio che ha meno di 24 ore, che e in uso o che serve a un aggiornamento in attesa del riavvio. Una cartella va via intera o resta intera.
- I collegamenti verso altre cartelle non vengono mai seguiti.
- Nessun profilo del Debloater spunta queste voci da solo: i file cancellati **non** tornano con Ripristina, e il riepilogo lo dice prima di applicare.
- Il Cestino non viene toccato.

## Da provare su un PC vero
- La pulizia con programmi e browser aperti.
