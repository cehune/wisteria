//
//  LightGeometry.h
//  wisteria
//
//  Created by celine on 2026-07-01.
//

#pragma once
#include "../common/Common.h"
using namespace wst;

// pdf for choosing a direction toward a point on a triangle
// 1. triangle has it's own cosine forshortening
// 2. it also remaps the distance from triangle to unit hemisphere, dividing the squared dist
// 3. and the probability of selecting that point within the triangle is 1 / area
inline float area_light_pdf(float3 a, float3 b, float3 c,
                            float3 refP, float3 lp, float numTri)
{
    float3 n       = cross(b - a, c - a);
    float  twoArea = length(n);                 // ||n|| = area of parallelagram
    if (twoArea <= 0.0f) return 0.0f;           // degenerate triangle

    float3 toLight = lp - refP;
    float  dist    = length(toLight);
    if (dist <= 0.0f) return 0.0f;              // reference point on the light

    // |wi . unitNormal|, clamped so edge-on triangles don't divide by zero
    float cosL = max(abs(dot(toLight, n)) / (dist * twoArea), 1e-4f);

    // area-measure pdf 1/(numTri*area), times the dA->dw Jacobian dist^2/cosL
    float area = 0.5f * twoArea;
    return dist * dist / (numTri * area * cosL);
}
