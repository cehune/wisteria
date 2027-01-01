//
//  Light.h
//  wisteria
//
//  Created by celine on 2026-07-01.
//
//  light sampling for shaders to call
//

#pragma once
#include <metal_stdlib>
#include "../../../engine/shading/common/SharedTypes.h"
#include "../../../engine/shading/lights/LightSampling.h"
#include "../../../engine/shading/lights/EnvironmentSampling.h"

using namespace metal;

// Fetch world-space triangle j of an area-light instance from the mega buffers.
inline void fetch_light_triangle(InstanceData inst, uint j,
                                 device const Vertex* verts, device const uint* indices,
                                 thread float3& A, thread float3& B, thread float3& C)
{
    uint base = inst.indexOffset + j * 3u;
    A = (inst.transform * verts[indices[base + 0]].position).xyz;
    B = (inst.transform * verts[indices[base + 1]].position).xyz;
    C = (inst.transform * verts[indices[base + 2]].position).xyz;
}

// NEE dispatcher
inline LightSample light_sample_Li(Light L, InstanceData inst, uint numLights,
                                   float3 refP, float triSel, float2 bary,
                                   device const Vertex* vertices, device const uint* indices)
{
    LightSample s;
    switch (L.type) {
        case LIGHT_AREA: {
            uint   numTri = inst.indexCount / 3u;
            // TODO: pick triangles based on surface area
            uint   j      = min(uint(triSel * float(numTri)), numTri - 1u);
            float3 A, B, C;
            fetch_light_triangle(inst, j, vertices, indices, A, B, C);
            s = light_sample_area(A, B, C, L.radiance, L.twoSided != 0u, refP, bary, numTri);
            break;
        }
        case LIGHT_POINT:
            s = light_sample_point(L.posOrDir, L.radiance, refP);
            break;
        case LIGHT_DIRECTIONAL:
            s = light_sample_directional(L.posOrDir, L.radiance);
            break;
        default:
            s = LightSample{};
    }
    s.pdf /= float(numLights);
    return s;
}

// ENVIRONMENTS
// Constant environment light
inline Spectrum env_radiance(float radiance) {
    return Spectrum(radiance);
}

// HDRI environment light
inline Spectrum env_radiance(texture2d<float, access::sample> envTex, float2 uv) {
    constexpr sampler skySampler(filter::nearest, s_address::repeat, t_address::clamp_to_edge);
    return envTex.sample(skySampler, uv, level(0)).rgb;
}

// generate light sample for an environment
inline LightSample light_sample_env(texture2d<float, access::sample> envTex,
                                    device const float* marginal, device const float* conditional,
                                    float2 uPixel, float2 uJitter)
{
    EnvSample es = env_sample(marginal, conditional, envTex.get_width(), envTex.get_height(),
                              uPixel, uJitter);
    LightSample s{};
    s.wi   = es.wi;
    s.Li   = env_radiance(envTex, es.uv);
    s.pdf  = es.pdf;
    s.dist = FLT_MAX;
    return s;
}
