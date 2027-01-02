//
//  ShadingNormal.h
//  wisteria
//
//  Created by celine on 2027-01-02.
//  smoothing normals over a mesh with shading normals
//


#pragma once
#include "../common/Common.h"
using namespace wst;

// get shading normal using vertex normals and barycentrics of the point
inline float3 interpolate_normal(float3 nA, float3 nB, float3 nC, float2 bc) {
    return normalize((1.0f - bc.x - bc.y) * nA + bc.x * nB + bc.y * nC);
}

/*
Shading Normal Self Intersection Fix
when the inner product of the geometric/shading normal are taken with the direction, they may
disagree about the sign. This is Iray's method to slightly un-rotate the shading normal
until they agree on the sign
TODO: just check in on PBRTs method
*/
inline float3 bend_shading_normal(float3 ns, float3 ng, float3 wo) {
    // ns is shading normal, ng is geometric normal
    // flip both if we're seeing it from the inside
    float side = dot(wo, ng) < 0.0f ? -1.0f : 1.0f;
    ns = ns * side;
    ng = ng * side;

    // reflect over the shading normal then check projection on the geometric normal
    float3 r        = reflect(-wo, ns);
    float  height   = dot(r, ng);

    // small epsilon to avoid shadow blotches
    float  clearing = min(0.9f * dot(wo, ng), 1e-3f);  // below wo's own height, so flat surfaces never bend
    
    if (height < clearing) { // most likely gets reflected under the surface
        // this ensures that the reflection is both above the geometric surface at least
        float missing_height = clearing - height;
        float ns_alignment = max(dot(ns, ng), 1e-3f);
        float push = missing_height / ns_alignment;

        // rotate ns so that it reflects wo just above clearing
        r = normalize(r + ns * push);
        ns = normalize(wo + r);
    }
    return ns * side; // unflip
}

// 
inline bool normals_agree(float3 ns, float3 ng, float3 wo, float3 wi) {
    return (dot(wo, ns) * dot(wi, ns) < 0.0f) == (dot(wo, ng) * dot(wi, ng) < 0.0f);
}
