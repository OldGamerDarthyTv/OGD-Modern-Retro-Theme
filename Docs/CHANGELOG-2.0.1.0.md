# OGD Modern Retro Theme 2.0.1.0 ALPHA (per il pubblico: 1.0.1.0 BETA) - 22/12/2026

Numero deciso da Luis il 22/12/2026 ("andiamo alla 2.0.1.0 con queste ultime modifiche"). I mod Windhawk OGD passano a `1.0.1.0-beta`.

- **Ripristino completo quando si disinstalla (corretto).** Il programma di disinstallazione è a 32 bit e avviava un PowerShell a 32 bit, che vede un altro registro: restavano le icone OGD e il mod in Windhawk, e la vecchia DLL dava errore. Ora il ripristino gira sempre a 64 bit, controlla che ogni originale sia tornato, archivia il backup solo se è riuscito e avvisa se qualcosa non torna. La domanda sul Retro Debloater ora propone Sì.
- **Recupero dei ripristini rimasti a metà**: al prossimo Applica o Ripristino gli originali delle icone si riprendono dai backup archiviati, anche se una versione precedente aveva salvato le icone OGD come originali.
- **Requisiti nel setup**: oltre a .NET 11, installa da winget PowerShell 7 e Windhawk quando mancano. Le voci sono già spuntate; chi non li vuole può togliere la spunta. La disinstallazione li lascia sul PC.
- **Controllo del PC all'avvio (corretto).** L'app restava in attesa del guardiano dei limiti di PowerShell e il primo controllo non partiva mai: DLL, stato e opzioni si sbloccavano solo dopo un Applica. Ora il controllo parte da solo appena l'app si apre.
- **DLL facoltativa**: resta nell'app per alleggerire Esplora file (niente Mica, finestre istantanee). I temi li applica il mod Windhawk, e la DLL lascia al tema la forma degli angoli.
- **Riquadro dei temi**: anteprime sempre in 16:9 e pagina con larghezza massima, adatte a finestre strette, 16:9, 21:9 e 32:9.
- **OGD Start rifatto**: ogni tema ha la struttura del suo Windows. 10: barra laterale, elenco dalla A alla Z con salto per lettera, riquadri a gruppi. 8: schermo intero con riquadri colorati e pagina di tutte le app. 7: colonna bianca, luoghi su vetro, "Tutti i programmi" e ricerca in basso. XP: fascia blu con l'utente, due colonne, freccia verde, "Disconnetti" e "Spegni computer". Tasto destro: "Aggiungi a Start".
- **OGD Start si chiude sempre**: al primo clic fuori, con il tasto Windows, con Esc e con un secondo clic su Start (prima poteva riaprirsi o restare bloccato).
- **Ricerca di OGD Start rifatta**: tutte le app di Windows e i collegamenti sul desktop, parole in qualsiasi ordine, senza accenti, iniziali, nomi inglesi, un errore di battitura; anche impostazioni e documenti, pure con l'indice di Windows spento.
