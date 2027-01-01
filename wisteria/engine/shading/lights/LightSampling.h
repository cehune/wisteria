//
//  LightSampling.h
//  wisteria
//
//  Created by celine on 2026-07-02.
//  Samples a light for NEE. LightSample holds the direction to it and the light (Li) arriving from it
//

#pragma once
#include "../common/Common.h"
#include "../common/Spectrum.h"
#include "LightGeometry.h"
using namespace wst;

struct LightSample {
    float3   wi;       // normalized direction from surface to light
    Spectrum Li;
    float    pdf;      // pdf of sampling point (from all lights)
    float    dist;     // FLT_MAX if env
    bool     isDelta;  // point or directional, a bsdf ray can never hit it
};

// uniform point on triangle ABC, one of numTri in the light mesh
inline LightSample light_sample_area(float3 A, float3 B, float3 C,
                                     Spectrum radiance, bool twoSided,
                                     float3 refP, float2 bary, uint numTri)
{
    // random barycentrics, sqrt keeps the points uniform over the area
    float  su0 = sqrt(bary.x);
    float  b0  = 1.0f - su0;
    float  b1  = bary.y * su0;
    float3 lp  = b0 * A + b1 * B + (1.0f - b0 - b1) * C;

    float3 n       = normalize(cross(B - A, C - A));
    float3 toLight = lp - refP;
    float  dist    = length(toLight);
    float3 wi      = toLight / dist;

    LightSample s{};
    s.wi   = wi;
    s.dist = dist;
    s.pdf  = area_light_pdf(A, B, C, refP, lp, float(numTri));
    s.Li   = (twoSided || dot(-wi, n) > 0.0f) ? radiance : Spectrum(0.0f);
    return s;
}

// point and directional lights only have one direction, so pdf = 1
inline LightSample light_sample_point(float3 pos, Spectrum intensity, float3 refP)
{
    float3 toLight = pos - refP;
    float  dist    = length(toLight);
    LightSample s;
    s.wi      = toLight / dist;
    s.Li      = intensity / (dist * dist);
    s.pdf     = 1.0f;
    s.dist    = dist;
    s.isDelta = true;
    return s;
}

inline LightSample light_sample_directional(float3 dir, Spectrum radiance)
{
    LightSample s;
    s.wi      = -dir;
    s.Li      = radiance;
    s.pdf     = 1.0f;
    s.dist    = FLT_MAX;
    s.isDelta = true;
    return s;
}
