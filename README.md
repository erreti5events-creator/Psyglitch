# PsyBass v0.2 - psytrance bass (grafica VB-1 / manga)

Synth di basso mono, piu' semplice e piu' preciso. Tutto il motore gira in oversampling 2x.

## Sezioni
- STRING (VB-1): corda fisica. Trascina il PLETTRO (pick position) e il PICKUP sul basso disegnato,
  come nel VB-1. Damper = smorzamento, Waveform = da rotondo a brillante, Volume, Octave.
- OSC 1 + OSC 2: in somma (Sine, Triangle, Saw, Square, Pulse), Octave, Semi, Fine, Level.
- SUB OSC: Sine / Triangle / Square, ottava +1 / 0 / -1 / -2, Level. Di default fuori dal filtro (basse pulite).
- FILTER 24 dB: ladder tarato sul registro del basso (30 Hz - 8 kHz), Env Amt in ottave, Key Track, Drive.
- FILTER ENV / AMP ENV: tempi da basso (attacco 0-20 ms, decay fino a 0.8/1.5 s, release 2-400 ms),
  il tempo che imposti e' quello reale (decay e release arrivano a -40 dB esatti).
- PUNCH: pitch envelope (fino a +24 st, 1-80 ms) e click d'attacco.
- OUTPUT: glide, legato, velocity, drive, volume. Oscilloscopio agganciato alla nota.

Fase degli oscillatori sempre azzerata a ogni nota: ogni attacco e' identico, come serve nella psytrance.

## Build
Workflow `.github/workflows/PsyBass_build-mac.yml` (macos-15, arm64): VST3 + AU.
Dopo il download: `sudo xattr -cr /Library/Audio/Plug-Ins/VST3/PsyBass.vst3`
(AU: /Library/Audio/Plug-Ins/Components/PsyBass.component)
Nota: i suoni salvati con la v0.1 non sono compatibili (i parametri sono cambiati).
