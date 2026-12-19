# PsyGlitch v0.2 - break machine (grafica Kykeon)

Multi-effetto a step sequencer per kick + basso, per i break della psytrance hi-tech.
Sincronizzato al tempo di Cubase. Uscita pulita con limiter trasparente (-0.3 dBFS, lookahead 1.5 ms compensato).

## Novita' v0.2
- Piu' effetti contemporaneamente: ogni effetto ha la sua lane; quelli attivi nello stesso step
  lavorano in serie, dall'alto in basso (Retrigger > Shuffler > Stretcher > ... > Echo).
- Retrigger stile Glitch 2: Timing (Free/Even/Triplet/Dotted), Initial/Final Speed, Transition, Decay, Pitch.
- Shuffler stile Glitch 2: Timing, Min/Max Time, Range, Shuffle, Repeat, Reverse.
- Stretcher stile Glitch 2: Speed, Grain Size, Jitter, Smoothing, GM Depth/Attack/Release (+ modo Tape).
- Retrigger, Shuffler e Stretcher hanno filtro (LP/HP/BP/BS, Freq, Q) e mixer (Mix, Pan, Volume).
- RANDOM = un effetto alla volta; +LAYER = aggiunge uno strato sopra (piu' effetti insieme).

## Sequencer
- Click su una cella vuota = disegna, su una piena = cancella; trascina per dipingere sulla stessa lane.
- Click destro (o Ctrl+click) = cancella sempre.
- Click sul nome di un effetto = mostra i suoi controlli.
- Pattern A-D automatizzabili; LIVE FX forza un effetto in piu' finche' resta attivo.

Nota: i pattern salvati con la v0.1 non vengono letti dalla v0.2.

## Build
Workflow: `.github/workflows/PsyGlitch_build-mac.yml` (macos-15, arm64, cache, Release).
Dopo il download: `sudo xattr -cr /Library/Audio/Plug-Ins/VST3/PsyGlitch.vst3`
