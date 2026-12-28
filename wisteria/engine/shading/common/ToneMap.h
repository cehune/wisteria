//
//  ToneMap.h
//  wisteria
//
//  Created by celine on 2026-12-27.
//

#pragma once
#include "Common.h"
using namespace wst;

// Khronos PBR Neutral. squeeze colors above 0.8 fading toward white
inline float3 tone_map_neutral(float3 c) {
    const float start = 0.8f - 0.04f;   // squeeze start
    const float fade  = 0.15f;          // rate of fade

    // take off the ~4% white reflection that dielectrics add on top of their color
    float low = min(c.x, min(c.y, c.z));
    c = c - (low < 0.08f ? low - 6.25f * low * low : 0.04f);

    float peak = max(c.x, max(c.y, c.z));
    if (peak < start) return c;

    // same slope as a straight line at `start`, and never quite reaches 1
    float d       = 1.0f - start;
    float newPeak = 1.0f - d * d / (peak + d - start);
    c = c * (newPeak / peak);           // scale all channels together to keep the hue

    float t = 1.0f - 1.0f / (fade * (peak - newPeak) + 1.0f);
    return c * (1.0f - t) + float3{newPeak, newPeak, newPeak} * t;
}

inline float3 expose(float3 c, float power) {
    return c * pow(2.0f, power);
}
