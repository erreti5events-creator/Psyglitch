# PsyGlitch v0.4 - timeline (grafica Kykeon)

Multi-effetto per kick + basso agganciato alla timeline del progetto (Cubase, Ableton Live).
Non c'e' piu' un pattern che si ripete: i blocchi stanno nelle battute del brano, quindi
il plugin dura quanto il progetto. Spostando il cursore nel DAW, PsyGlitch suona gli effetti
che si trovano in quel punto.

## Timeline
- Una riga per effetto. Click su uno spazio vuoto = nuovo blocco (trascina per allungarlo).
- Trascina un blocco per spostarlo, i bordi per accorciarlo/allungarlo.
- Doppio click o click destro (Ctrl+click) su un blocco = cancella.
- Blocchi di effetti diversi nello stesso punto lavorano in serie, dall'alto in basso.
- SNAP (1 bar ... 1/32, Off), FOLLOW (la vista segue il cursore), zoom con - / + o Cmd + rotella,
  scorrimento con Shift + rotella o trascinando il righello.
- RANDOM 4 BAR / +LAYER / CLEAR 4 BAR: lavorano sulle 4 battute dove sta il cursore (o l'inizio della vista).

## Automazioni
- Triangolo a sinistra del nome = apre/chiude le automazioni di quell'effetto.
- "+ AUTO" = aggiungi un parametro di quell'effetto (ogni effetto ha i suoi). La x lo toglie.
- Nella riga: click = nuovo punto, trascina i punti, doppio click / click destro = cancella.
- Dove c'e' un'automazione, il suo valore sostituisce la manopola (che resta il valore base).

## Ableton Live
VST3 e AU. In Live: Impostazioni > Plug-in > "Usa cartelle di sistema plug-in VST3" (o Audio Units) su On, poi Rescan.
Funziona con loop, salti del cursore, trasporto fermo (passa il segnale pulito) e buffer di qualsiasi dimensione.

## Build
Workflow: `.github/workflows/PsyGlitch_build-mac.yml` (macos-15, arm64): produce VST3 e AU.
- VST3 -> /Library/Audio/Plug-Ins/VST3/   AU -> /Library/Audio/Plug-Ins/Components/
- poi: sudo xattr -cr sul file installato

Nota: i pattern della v0.3 non vengono convertiti (la v0.4 parte con un break di esempio nelle prime 4 battute).
