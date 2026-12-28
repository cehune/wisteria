//
//  Spherical.h
//  wisteria
//
//  Created by celine on 2026-12-26.
//
// Sampling warp from uv to sphere and versa vice

#pragma once
#include "../common/Common.h"
using namespace wst;

inline float2 direction_to_equirect_uv(float3 d) {
    // mainly used for hdris, given a direction going literally anywhere, convert to uv
    // equirectangular coords
    float3 dir = normalize(d);
    float u = atan2(dir.z, dir.x) * (0.5f / Pi) + 0.5f;
    float v = acos(clamp(dir.y, -1.0f, 1.0f)) / Pi;
    return float2{u, v};
}

inline float3 equirect_uv_to_direction(float2 uv) {
    float phi = 2 * Pi * (uv.x - 0.5f);
    float theta = Pi * uv[1];

    return float3{sin(theta)*cos(phi), cos(theta), sin(theta)*sin(phi)};
}
