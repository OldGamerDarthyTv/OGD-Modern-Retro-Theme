# OGD Modern Retro Theme 2.0.1.12 DEV

## Retro Debloater: pulizia dei file temporanei
Tre voci nuove nel passo "Modifiche a Windows", scheda **Pulizia file temporanei**:
- **File temporanei dei programmi**: `AppData\Local\Temp`.
- **File temporanei di Windows**: `Windows\Temp`.
- **Segnalazioni di errore vecchie**: i rapporti sugli errori dei programmi.

A fine lavoro l'app dice quanto spazio ha liberato e quanti elementi ha lasciato.

## Corretto: tornare a OGD Start
Dopo "Usa lo Start di Windows" non c'era un modo chiaro per tornare indietro. Ora:
- **Maiusc+clic** sul pulsante Start rimette OGD Start e la scelta resta (prima valeva una volta sola);
- cercare **OGD Start** nello Start di Windows e aprirlo rimette il nostro;
- la Home dell'app lo segnala, con il pulsante **Torna a OGD Start**;
- **Applica** con OGD Start spuntato lo rimette;
- prima di passare allo Start di Windows, un avviso spiega come si torna.

L'aggiornamento con il setup non cambia la scelta fatta.

## Nuovo in OGD Start (temi Windows 10 e Windows 8)
- **I riquadri si spostano** trascinandoli: dentro una sezione, in un'altra sezione o tra le app fissate. Prima l'ordine lo decideva solo l'uso.
- **Ridimensiona** nel clic destro: piccolo, medio, largo, grande.
- **Clic destro sul titolo di una sezione**: spostarla prima o dopo, oppure tornare all'ordine automatico.
- **Aggiunte di recente** in cima all'elenco (Windows 10): i programmi installati nell'ultima settimana.
- **Menu ridimensionabile** dal bordo in alto e da quello a destra (Windows 10).
- **Esegui come altro utente** nel clic destro dei programmi, in tutti i temi.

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
