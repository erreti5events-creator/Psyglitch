#pragma once
// Parametri automatizzabili nella timeline, per ogni effetto (lane)
#include <vector>
#include "PsyGlitchDSP.h"

namespace pg
{
struct AutoParamDef { const char* id; const char* label; };

inline const std::vector<AutoParamDef>& autoParams (int lane)
{
    static const std::vector<AutoParamDef> table[kNumFx] =
    {
        { { "rtInit", "Initial Speed" }, { "rtFinal", "Final Speed" }, { "rtTrans", "Transition" }, { "rtDecay", "Decay" }, { "rtPitch", "Pitch" },
          { "rtFFreq", "Filter Freq" }, { "rtFQ", "Filter Q" }, { "rtMix", "Mix" }, { "rtPan", "Pan" }, { "rtVol", "Volume" } },
        { { "shMin", "Min Time" }, { "shMax", "Max Time" }, { "shRange", "Range" }, { "shShuffle", "Shuffle" }, { "shRepeat", "Repeat" }, { "shRev", "Reverse" },
          { "shFFreq", "Filter Freq" }, { "shFQ", "Filter Q" }, { "shMix", "Mix" }, { "shPan", "Pan" }, { "shVol", "Volume" } },
        { { "stSpeed", "Speed" }, { "stGrain", "Grain Size" }, { "stJitter", "Jitter" }, { "stSmooth", "Smoothing" }, { "stGmDepth", "GM Depth" },
          { "stFFreq", "Filter Freq" }, { "stFQ", "Filter Q" }, { "stMix", "Mix" }, { "stPan", "Pan" }, { "stVol", "Volume" } },
        { { "rvSpeed", "Speed" } },
        { { "tpTime", "Time" }, { "tpCurve", "Curve" } },
        { { "lpLen", "Loop Length" } },
        { { "gtDiv", "Rate" }, { "gtWidth", "Width" }, { "gtSmooth", "Smooth" } },
        { { "flFrom", "From" }, { "flTo", "To" }, { "flReso", "Reso" } },
        { { "psFrom", "From" }, { "psTo", "To" }, { "psMix", "Mix" } },
        { { "fsFrom", "From" }, { "fsTo", "To" }, { "fsMix", "Mix" } },
        { { "cbFreq", "Freq" }, { "cbFb", "Feedback" }, { "cbDamp", "Damp" }, { "cbMix", "Mix" } },
        { { "phSpectrum", "Spectrum" }, { "phDepth", "Depth" }, { "phFb", "Feedback" }, { "phMix", "Mix" }, { "phPhase", "Phase" } },
        { { "fgDepth", "Depth" }, { "fgDelay", "Delay" }, { "fgMix", "Mix" }, { "fgAutomix", "Automix" }, { "fgFb", "Feedback" }, { "fgDrive", "Drive" }, { "fgPhase", "Phase" } },
        { { "ecDiv", "Time" }, { "ecFb", "Feedback" }, { "ecTone", "Tone" }, { "ecMix", "Mix" } },
    };
    return table[std::clamp (lane, 0, kNumFx - 1)];
}
} // namespace pg
