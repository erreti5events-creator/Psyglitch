#pragma once
// Preset di fabbrica PsyBass v0.2 (valori in unita' reali; choice = indice, bool = 0/1)
#include <vector>
#include <utility>

namespace pb
{
struct Model { const char* name; const char* desc; std::vector<std::pair<const char*, float>> values; };

inline const std::vector<Model>& getModels()
{
    static const std::vector<Model> m =
    {
        { "VB-1 Classic", "Solo corda: pluck rotondo e decay naturale. Sposta plettro e pickup sul basso.",
          { { "vbLevel", 0.85f }, { "o1Level", 0.0f }, { "subLevel", 0.3f }, { "cutoff", 6000.0f }, { "reso", 0.05f },
            { "fEnv", 0.0f }, { "fKey", 0.3f }, { "aD", 600.0f }, { "aS", 1.0f }, { "aR", 30.0f } } },
        { "VB-1 Rolling", "Corda smorzata col filtro che si chiude: il rolling della full-on.",
          { { "vbLevel", 0.9f }, { "vbWave", 0.35f }, { "vbPick", 0.3f }, { "vbPickup", 0.22f }, { "vbDamper", 0.66f },
            { "o1Level", 0.0f }, { "cutoff", 900.0f }, { "reso", 0.2f }, { "fEnv", 0.35f }, { "fD", 110.0f }, { "fS", 0.0f },
            { "aD", 250.0f }, { "aS", 0.6f }, { "aR", 20.0f }, { "subLevel", 0.3f }, { "drive", 0.2f }, { "click", 0.1f } } },
        { "Full-On Saw", "Saw singolo nel ladder chiuso, decay corto: il basso full-on per eccellenza.",
          { { "vbLevel", 0.0f }, { "o1Wave", 2 }, { "o1Level", 1.0f }, { "subLevel", 0.35f }, { "cutoff", 170.0f }, { "reso", 0.3f },
            { "fEnv", 0.62f }, { "fD", 105.0f }, { "fS", 0.0f }, { "fR", 40.0f }, { "fKey", 0.6f },
            { "aA", 0.2f }, { "aD", 220.0f }, { "aS", 0.55f }, { "aR", 18.0f }, { "drive", 0.2f } } },
        { "HiTech Zap", "Hi-tech: saw + square un'ottava sopra, risonanza alta, pitch envelope velocissimo e drive.",
          { { "vbLevel", 0.0f }, { "o1Wave", 2 }, { "o1Level", 0.9f }, { "o2Wave", 3 }, { "o2Oct", 1 }, { "o2Level", 0.35f },
            { "cutoff", 120.0f }, { "reso", 0.62f }, { "fEnv", 0.85f }, { "fD", 48.0f }, { "fS", 0.0f }, { "fR", 22.0f },
            { "pitchAmt", 24.0f }, { "pitchTime", 9.0f }, { "aA", 0.1f }, { "aD", 110.0f }, { "aS", 0.25f }, { "aR", 12.0f },
            { "drive", 0.45f }, { "click", 0.25f }, { "subLevel", 0.3f } } },
        { "HiTech Click Roll", "Pulse stretta, click marcato e decay cortissimi: rolling veloce a 180+ BPM.",
          { { "vbLevel", 0.0f }, { "o1Wave", 4 }, { "o1Level", 0.8f }, { "o2Wave", 2 }, { "o2Oct", 1 }, { "o2Semi", 7 }, { "o2Level", 0.25f },
            { "cutoff", 300.0f }, { "reso", 0.5f }, { "fEnv", 0.6f }, { "fD", 35.0f }, { "fS", 0.0f },
            { "pitchAmt", 12.0f }, { "pitchTime", 5.0f }, { "click", 0.5f },
            { "aD", 90.0f }, { "aS", 0.15f }, { "aR", 10.0f }, { "drive", 0.35f }, { "subLevel", 0.3f } } },
        { "Dark Rubber", "Darkpsy gommoso: square + saw scordato, risonanza piena, glide in legato.",
          { { "vbLevel", 0.0f }, { "o1Wave", 3 }, { "o1Level", 0.7f }, { "o2Wave", 2 }, { "o2Fine", 12.0f }, { "o2Level", 0.5f },
            { "cutoff", 230.0f }, { "reso", 0.66f }, { "fEnv", 0.5f }, { "fD", 170.0f }, { "fS", 0.1f },
            { "glide", 35.0f }, { "legato", 1 }, { "pitchAmt", 7.0f }, { "pitchTime", 40.0f }, { "drive", 0.3f }, { "subLevel", 0.3f } } },
        { "Forest Squelch", "Forest/dark: saw con risonanza alta e glide, squelch organico.",
          { { "vbLevel", 0.0f }, { "o1Wave", 2 }, { "o1Level", 0.8f }, { "o2Wave", 4 }, { "o2Oct", -1 }, { "o2Level", 0.4f },
            { "cutoff", 300.0f }, { "reso", 0.8f }, { "fEnv", 0.7f }, { "fD", 190.0f }, { "fS", 0.0f }, { "fKey", 0.3f },
            { "aD", 260.0f }, { "aS", 0.4f }, { "drive", 0.4f }, { "glide", 60.0f }, { "legato", 1 }, { "subLevel", 0.3f } } },
        { "Sub Thump", "Quasi solo sub con un thump di pitch: per layer e progressive.",
          { { "vbLevel", 0.0f }, { "o1Wave", 1 }, { "o1Level", 0.3f }, { "subWave", 0 }, { "subOct", 1 }, { "subLevel", 0.9f },
            { "cutoff", 400.0f }, { "fEnv", 0.3f }, { "fD", 80.0f }, { "pitchAmt", 12.0f }, { "pitchTime", 25.0f },
            { "aD", 200.0f }, { "aS", 0.15f }, { "aR", 20.0f }, { "click", 0.15f } } },
        { "String + Saw", "Corda VB-1 e saw insieme nel ladder: il corpo della corda con il morso del synth.",
          { { "vbLevel", 0.7f }, { "o1Wave", 2 }, { "o1Level", 0.4f }, { "cutoff", 600.0f }, { "reso", 0.3f },
            { "fEnv", 0.45f }, { "fD", 100.0f }, { "fS", 0.0f }, { "drive", 0.25f }, { "subLevel", 0.3f } } },
    };
    return m;
}
} // namespace pb
