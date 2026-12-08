#pragma once

// Все идентификаторы параметров лежат здесь, в одном месте.
// Опечатка = ошибка компиляции, а не вылет плагина внутри FL Studio.
namespace PID
{
#define VF_ID(name) inline constexpr const char* name = #name;

    // общие
    VF_ID (inGain)  VF_ID (outGain)  VF_ID (masterMix)  VF_ID (ceiling)

    // 1 Clean
    VF_ID (clOn)  VF_ID (clHpf)  VF_ID (clMud)  VF_ID (clHarsh)  VF_ID (clMix)
    // 2 Leveler
    VF_ID (c1On)  VF_ID (c1Thresh)  VF_ID (c1Ratio)  VF_ID (c1Attack)  VF_ID (c1Release)  VF_ID (c1Mix)
    // 3 De-ess
    VF_ID (deOn)  VF_ID (deFreq)  VF_ID (deThresh)  VF_ID (deRange)  VF_ID (deMix)
    // 4 Punch
    VF_ID (c2On)  VF_ID (c2Thresh)  VF_ID (c2Ratio)  VF_ID (c2Attack)  VF_ID (c2Release)  VF_ID (c2Mix)
    // 5 Saturation
    VF_ID (saOn)  VF_ID (saType)  VF_ID (saDrive)  VF_ID (saTone)  VF_ID (saMix)
    // 6 Tone
    VF_ID (toOn)  VF_ID (toBody)  VF_ID (toPresence)  VF_ID (toAir)  VF_ID (toMix)
    // 7 Doubler
    VF_ID (drOn)  VF_ID (drTime)  VF_ID (drDepth)  VF_ID (drWidth)  VF_ID (drMix)
    // 8 Delay
    VF_ID (dlOn)  VF_ID (dlTime)  VF_ID (dlFeedback)  VF_ID (dlTone)  VF_ID (dlDuck)  VF_ID (dlPing)  VF_ID (dlMix)
    // 9 Reverb
    VF_ID (rvOn)  VF_ID (rvSize)  VF_ID (rvDamp)  VF_ID (rvPre)  VF_ID (rvLow)  VF_ID (rvHigh)  VF_ID (rvMix)

#undef VF_ID
}
