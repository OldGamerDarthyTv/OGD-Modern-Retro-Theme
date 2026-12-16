# Brief per l'IA grafica: anteprime del tema "leggero" OGD RetroShell

Da incollare così com'è nella chat con l'IA grafica (ChatGPT). Progetto di riferimento: `Docs/PROGETTO-TEMA-ELECTRON.md`.

---

## Chi siamo e cosa serve

Sei il grafico di **#OGD Productions** per l'app **OGD RetroShell**, che rende Windows 11 piatto e reattivo
senza spostare niente. Stiamo preparando un tema "leggero" per Windows 11 con lo stesso aspetto dell'app:
colori **pieni e opachi**, piatti, **niente vetro, niente trasparenze, niente sfocature**, angoli squadrati.

Ti chiediamo le **anteprime** (immagini di esempio, non grafica di sistema) delle **tre varianti** del tema:
**Dark**, **Light** e **#OGD**. Servono nell'app per far scegliere la variante e nella pagina del progetto.

## Cosa disegnare per ogni variante

Per ognuna delle tre varianti, tre anteprime:

1. **Finestra di Esplora file**: una finestra con barra del titolo, barra dei comandi, riquadro di navigazione a
   sinistra con cartelle generiche (Desktop, Documenti, Immagini, Musica, Download), elenco di file a destra con
   nomi inventati e generici, barra di stato in basso. Una cartella selezionata nel colore d'accento.
2. **Barra delle applicazioni**: la barra in basso a tutta larghezza con pulsante Start al centro o a sinistra,
   5-6 icone di app generiche, area di notifica con orologio `12:00` e data `16/12/2026`.
3. **Menu**: un menu contestuale (tasto destro) aperto sopra il desktop, con 6-8 voci generiche (Apri, Copia,
   Incolla, Rinomina, Elimina, Proprietà) e una voce evidenziata nel colore d'accento.

Le posizioni di menu, pulsanti e barre sono **quelle normali di Windows 11**: il tema cambia solo i colori.

## Tavolozza esatta (usa SOLO questi colori)

### Dark
| Ruolo | Colore |
|---|---|
| Fondo / desktop dietro le finestre | `#0b0b0f` |
| Barre laterali, barra delle applicazioni | `#121218` |
| Finestre e pannelli | `#17171f` |
| Pannelli rialzati, menu | `#1e1e28` |
| Linee e bordi (1 px) | `#2a2a36` |
| Testo | `#f2efe6` |
| Testo secondario | `#a39f94` |
| Accento (selezione, Start, voce evidenziata) | `#e8b84a` |
| Barra del titolo | come la finestra, `#17171f` |

### Light
| Ruolo | Colore |
|---|---|
| Fondo / desktop dietro le finestre | `#f4f1ea` |
| Barre laterali, barra delle applicazioni | `#ebe6da` |
| Finestre e pannelli | `#ffffff` |
| Pannelli rialzati, menu | `#f7f3ea` |
| Linee e bordi (1 px) | `#d9d2c2` |
| Testo | `#1d1a14` |
| Testo secondario | `#6d675a` |
| Accento | `#b8860b` |
| Barra del titolo | come la finestra, `#ffffff` |

### #OGD (nero e oro)
| Ruolo | Colore |
|---|---|
| Fondo, barra delle applicazioni | `#0b0b0f` |
| Finestre e pannelli | `#17171f` |
| Menu | `#1e1e28` |
| Linee e bordi (1 px) | `#2a2a36` |
| Testo | `#f2efe6` |
| Testo secondario | `#a39f94` |
| Accento | oro `#e8b84a` |
| **Barra del titolo della finestra attiva** | **oro `#e8b84a` con testo `#0b0b0f`** |
| Barra del titolo inattiva | `#17171f` con testo `#a39f94` |
| Pulsante Start e icona attiva sulla barra | oro `#e8b84a` |

Niente sfumature, niente ombre marcate (al massimo un'ombra lieve sotto i menu), niente riflessi.
Carattere: un sans-serif pulito simile a quello di Windows (es. Inter o Segoe-like), testo a 14 px a scala 1:1.

## Misure e formati

| File | Misura | Note |
|---|---|---|
| Finestra di Esplora file | **1600 × 1000 px** | finestra intera con 40 px di fondo intorno |
| Barra delle applicazioni | **1920 × 120 px** | barra alta 48 px appoggiata in basso, sopra un pezzo di desktop |
| Menu | **800 × 800 px** | menu su un pezzo di desktop |
| Miniatura per l'app | **480 × 300 px** | una per variante: riassunto (finestra + barra) |

- Formato: **PNG**, sRGB, senza trasparenza (fondo pieno), 72 dpi.
- Anche una versione **@2x** (doppia misura) di ogni file, con suffisso `@2x`.

## Nomi dei file (senza `#`)

```
OGD-Tema-Dark-esplora.png      OGD-Tema-Dark-barra.png      OGD-Tema-Dark-menu.png      OGD-Tema-Dark-miniatura.png
OGD-Tema-Light-esplora.png     OGD-Tema-Light-barra.png     OGD-Tema-Light-menu.png     OGD-Tema-Light-miniatura.png
OGD-Tema-OGD-esplora.png       OGD-Tema-OGD-barra.png       OGD-Tema-OGD-menu.png       OGD-Tema-OGD-miniatura.png
```

più le stesse con `@2x` prima di `.png` (es. `OGD-Tema-OGD-esplora@2x.png`). Nei nomi dei file si scrive
**`OGD`**, mai `#OGD`; il `#` va bene solo nei testi dentro le immagini.

## Icone

Le icone **esistenti di OGD RetroShell (set v2/v3)** restano la base: usale o imitane lo stile per cartelle, file e
app nelle anteprime. Non disegnare un nuovo set di icone.

## Cosa NON fare

- **Nessun marchio di terzi**: niente logo Windows né la bandierina a quattro quadrati, niente logo Microsoft, niente
  loghi di app reali (browser, Office, Steam, giochi...). Il pulsante Start è un simbolo generico o il logo #OGD.
- Niente schermate vere di Windows ricalcate o incollate: le anteprime sono disegni originali.
- Niente nomi di persone reali, percorsi personali o dati veri nelle finestre: solo nomi generici
  (es. `Progetto.txt`, `Foto vacanze`, `Relazione 2026.pdf`).
- Niente vetro, trasparenze, sfocature, effetti "Aero".
- Non spostare elementi rispetto a Windows 11.

## Consegna

Un unico file **`OGD-Tema-anteprime.zip`** con dentro i 24 PNG (12 normali + 12 `@2x`), tutti nella radice dello zip.
Se qualcosa della tavolozza non torna o manca un'informazione, chiedi prima di inventare.
