# Quattro skin: Windows 10, 8, 7 e XP (APPROVATO il 22/12/2026, realizzato nella 2.0.0.8 ALPHA)

Richiesta di Luis (22/12/2026): nell'app si sceglie la skin stile Windows 10, 8, 7 o XP e si installa solo quella; a parte si scelgono icone e il resto che offriva RetroShell.

Approvazione di Luis (22/12/2026): "si devono poter scegliere tutti"; poi "e poi nel caso fare lo switch tra i temi" e "deve esser compatibile anche con windhawk 2.0 sia beta che stabile".

## Come è fatto
- **Scelta**: un solo valore dell'utente, `HKCU\Software\OGD\RetroShell\Skin`, `Skin` = `win10`, `win8`, `win7`, `winxp`. Lo scrivono l'app e OGD Start; il mod lo ascolta e cambia al volo.
- **Cambio rapido**: pulsante "Passa subito a questo tema" nell'app (motore: `tema --imposta <id>`) e pennello in basso in OGD Start.
- **Windhawk 2.0**: arriva senza compilatore. Il setup porta una copia già compilata del mod (`Patch\Assets\Windhawk\ogd-completo.dll`, fatta con `Tools\Windhawk\Compila-Mod.ps1`), usata quando il compilatore manca. **Dopo ogni modifica al mod va rifatta**: app e CI rifiutano una copia che non viene dal sorgente attuale.
- **Prove**: `Tools\CI\Test-Windhawk.ps1` con i veri Windhawk 1.7.3 e 2.0.0-beta.1. La 2.0 stabile al 22/12/2026 non è uscita: il modulo la riconosce dai file, non dal numero, ma va riprovata quando esce.

## Strade considerate
| Strada | Pro | Contro |
|---|---|---|
| **A. Una scelta "Skin" nel mod unico, OGD Start abbinato** (consigliata) | un solo mod; si cambia skin senza ricompilare; ripristino già pronto | il motore di stile va ampliato (sfumature, forma del pulsante Start) |
| B. Un mod per ogni skin | file più piccoli | quattro mod da compilare e aggiornare; due accesi insieme si scontrano |
| C. Stili di finestra completi (`.msstyles`) | anche pulsanti e caselle dei programmi cambiano | servono stili non firmati e l'inserimento nei processi critici, che resta spento |

## Cosa cambia ogni skin
- **Barra**: colore o sfumatura, forma dei pulsanti, segno delle app aperte, pulsante Start con il logo OGD.
- **OGD Start**: disposizione e colori della skin (10 e 8 a riquadri, 7 e XP a due colonne).
- **Finestre di Esplora file e dialoghi**: angoli, colore pieno della barra del titolo, bordo.
- **Facoltativi, con una spunta ciascuno**: icone, sfondo, OGD Start, barre dei dischi, orologio, volume.

## Limiti
- Il colore del titolo vale per le finestre di Esplora risorse, non per tutti i programmi.
- Windows 11 accetta per il titolo solo un colore pieno: niente vetro vero (7) e niente pulsanti grandi di XP.
- Solo grafica originale OGD: nessun logo, icona, suono o sfondo di Microsoft.

## Ordine di lavoro proposto
1. Scelta della skin nell'app e nel mod, con Windows 10 (c'è già quasi tutta).
2. Windows 7 e Windows XP: sfumature e pulsante Start.
3. Windows 8.
4. Icone e sfondi abbinati.
