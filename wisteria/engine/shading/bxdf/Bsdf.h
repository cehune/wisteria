//
//  Bsdf.h
//  wisteria
//
//  
//  Created by celine on 2026-07-09.
//. BxDF dispatch
//

#pragma once
#include "../common/Common.h"
#include "../common/Spectrum.h"
#include "../common/SharedTypes.h"   // Material, MaterialType
#include "BsdfSample.h"
#include "Lambertian.h"
#include "Conductor.h"
#include "Dielectric.h"
using namespace wst;

/*
Mind that the args for each of the material types are going to be different!
*/

// perceptual roughness -> GGX alpha, clamped away from 0.
inline float bsdf_alpha(Material mat) {
    float r = max(mat.roughness, 1e-3f);
    return r * r;
}

// True for materials who perfectly reflect
inline bool bsdf_is_delta(Material mat) {
    return (mat.type == MATERIAL_DIELECTRIC || mat.type == MATERIAL_CONDUCTOR)
        && mat.roughness <= 0.0f;
}

inline BSDFSample bsdf_sample(Material mat, float3 wo, float2 u, float uDiscrete) {
    // uDiscrete is optional number only needed for some materials
    if (mat.type == MATERIAL_CONDUCTOR) {
        if (bsdf_is_delta(mat))
            return conductor_smooth_sample(mat.albedo, mat.conductorEta, mat.conductorK,
                                            mat.hasComplexIOR != 0, wo);
        return conductor_sample(mat.albedo, mat.conductorEta, mat.conductorK,
                                 mat.hasComplexIOR != 0, bsdf_alpha(mat), wo, u);
    }
    if (mat.type == MATERIAL_DIELECTRIC) {
        if (bsdf_is_delta(mat)) // smooth, otherwise rough by bsdf_alpha
            return dielectric_smooth_sample(mat.albedo, mat.eta, wo, uDiscrete);
        return dielectric_sample(mat.albedo, bsdf_alpha(mat), mat.eta, wo, u, uDiscrete);
    }
    return lambertian_sample(mat.albedo, wo, u);
}

inline Spectrum bsdf_eval(Material mat, float3 wo, float3 wi) {
    if (bsdf_is_delta(mat)) return Spectrum(0.0f);
    if (mat.type == MATERIAL_CONDUCTOR)
        return conductor_eval(mat.albedo, mat.conductorEta, mat.conductorK,
                               mat.hasComplexIOR != 0, bsdf_alpha(mat), wo, wi);
    if (mat.type == MATERIAL_DIELECTRIC)
        return dielectric_eval(mat.albedo, bsdf_alpha(mat), mat.eta, wo, wi);
    return lambertian_eval(mat.albedo, wo, wi);
}

inline float bsdf_pdf(Material mat, float3 wo, float3 wi) {
    if (bsdf_is_delta(mat)) return 0.0f;
    if (mat.type == MATERIAL_CONDUCTOR)
        return conductor_pdf(bsdf_alpha(mat), wo, wi);
    if (mat.type == MATERIAL_DIELECTRIC)
        return dielectric_pdf(bsdf_alpha(mat), mat.eta, wo, wi);
    return lambertian_pdf(wo, wi);
}
