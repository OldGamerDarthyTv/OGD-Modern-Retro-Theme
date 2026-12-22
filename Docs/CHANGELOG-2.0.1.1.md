# OGD Modern Retro Theme 2.0.1.1 DEV - 22/12/2026

I mod Windhawk OGD passano a `2.0.1.1-dev`.

- **Esplora risorse non si blocca più quando il mod viene aggiornato.** A ogni ricarica il mod chiedeva a Windows di rileggere da capo gli elementi della barra: in un Esplora risorse già in uso XAML poteva chiudere il programma (errore 0xc000027b in Windows.UI.Xaml.dll). Ora il collegamento con la barra è uno solo per ogni avvio di Esplora risorse, e la versione nuova del mod riprende quello già aperto.
- Aggiornando dalla 1.0.1.0 o precedenti, lo stile della barra torna al riavvio di Esplora risorse, che l'app fa da sola alla fine di Applica.
- **Prove**: il mod viene sostituito più volte nello stesso Esplora risorse, con Windhawk 1.7.3 e 2.0 beta.
