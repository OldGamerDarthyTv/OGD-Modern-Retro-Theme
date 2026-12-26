# OGD Modern Retro Theme 2.0.1.4 DEV - 25/12/2026

## Correzioni
- **Portatile a batteria**: Applica installava OGD Start e le barre dei dischi, ma non riusciva ad avviarli. Windows non fa partire un'attività pianificata a batteria se non le viene detto, e non segnala errori. Il difetto c'era anche nelle versioni precedenti.
- Corretta allo stesso modo la partenza di Esplora risorse, usata quando Windows non lo riavvia da solo.

## Avvisi
- Se OGD Start, le barre dei dischi o Esplora risorse non partono, Applica lo dice e finisce con "NON tutto è riuscito".
- Lo stato dell'app distingue OGD Start attivo da OGD Start installato ma fermo.

## Strumenti
- `COMPILA-TUTTO.cmd` mette sul Desktop il setup e lo zip dell'SDK (sorgenti pronti da compilare). Con `Build-All.ps1` si chiede con `-SulDesktop`.

## Limiti
- La causa dei blocchi di Esplora risorse non è ancora nota: non è stata toccata in questa versione.
- I mod Windhawk cambiano solo numero (`2.0.1.4-dev`).
