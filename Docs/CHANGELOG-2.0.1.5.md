# OGD Modern Retro Theme 2.0.1.5 DEV - 26/12/2026

## Correzioni
- **Orologio, CPU e RAM del desktop davanti ad app e giochi**: all'accesso a Windows, senza altre finestre aperte, il mod metteva i widget subito dopo la barra delle applicazioni, che è "sempre in primo piano", e Windows passava loro la stessa proprietà. Ora restano sul desktop; se diventano "sempre in primo piano" per un altro motivo, tornano al loro posto al primo aggiornamento.
- **Esplora risorse mai come amministratore**: tolti gli avvii diretti con permessi elevati (riavvio, Rimuovi tutto, DLL). Dopo ogni riavvio fatto dall'app si controllano i permessi: se sono da amministratore, Esplora risorse viene chiuso e fatto riaprire con quelli normali. Avviato come amministratore può cadere entro pochi secondi in `twinui.pcshell.dll` (0x80270233).
- L'app aspetta fino a 8 secondi (prima 4) che sia Windows a riaprire Esplora risorse, prima di farlo da sola.

## Limiti
- La protezione vale per i riavvii fatti dalla nostra app, non per quelli di altri programmi.
- I blocchi in `Windows.UI.Xaml.dll` (0xc000027b) sono un problema diverso: causa non nota, non toccati.
