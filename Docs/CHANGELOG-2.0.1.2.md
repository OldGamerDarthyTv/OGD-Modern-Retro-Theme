# OGD Modern Retro Theme 2.0.1.2 DEV - 22/12/2026

I mod Windhawk OGD passano a `2.0.1.2-dev`. Comprende la correzione della 2.0.1.1 (`CHANGELOG-2.0.1.1.md`).

- **Il setup usa il nome nuovo dappertutto**: immagine laterale e cartella del programma, ora `C:\Program Files\OGD PRODUCTIONS\OGD Modern Retro Theme`.
- **Il setup dice quale versione precedente toglie** (pagina "Pronto per l'installazione") e la toglie prima di installare. Non chiede più se usare una cartella "che esiste già".
- La cartella vecchia `OGD RetroShell` sparisce. Sfondo in uso, sfondi recenti, temi salvati e collegamenti fissati vengono portati alla cartella nuova (`Patch\Move-Folder.ps1`, registro in `%LOCALAPPDATA%\OGD\RetroShell\cambio-cartella.log`).
- Restano col vecchio nome, apposta: cartelle dei dati, chiavi di registro e attività pianificate, così "Rimuovi tutto" continua a funzionare.
- Limite: i percorsi vengono aggiornati per l'utente che installa; altri utenti dello stesso PC devono riscegliere lo sfondo OGD.
- **Temi Windows 7 e XP: sfumature di nuovo giuste.** Nella 2.0.1.1 DEV il cambio di numero le aveva rovinate (la 2.0.1.0 BETA non ha il problema). Ora il mod non si compila se una sfumatura non e valida.
