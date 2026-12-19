# PsyGlitch v0.1 - break machine (grafica Kykeon)

Multi-effetto a step sequencer per kick + basso, per i break della psytrance hi-tech.
Si sincronizza al tempo di Cubase. Uscita pulita con limiter trasparente (-0.3 dBFS, 1.5 ms di lookahead compensato).

## Uso
1. Mettilo come insert sulla traccia (o sul gruppo) kick + basso.
2. Disegna i blocchi nella griglia: ogni riga e' un effetto, ogni colonna uno step. Click = aggiungi/togli, trascina per dipingere.
3. Step consecutivi dello stesso effetto diventano un blocco unico (TIE): un retrigger su 4 step e' un'unica ripetizione lunga.
4. Pattern A-D: puoi automatizzare il parametro "Pattern" in Cubase per cambiare break durante il brano.
5. LIVE FX: forza un effetto su tutto finche' resta attivo, ottimo da automatizzare per i break a mano.

## Effetti
Retrigger, Shuffler, Stretcher (Tape/Grain), Reverser, Tape Stop (Stop/Start), Gater, Looper,
Filter (sweep From>To), Freq Shift (sweep), Comb Reso, Pitch Grain (sweep), Echo ping-pong.

## Build
Workflow: `.github/workflows/PsyGlitch_build-mac.yml` (macos-15, arm64, con cache e Release).
Dopo il download: `xattr -cr` sul file PsyGlitch.vst3 nella cartella VST3.
