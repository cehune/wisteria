//
//  Lambertian.h
//  wisteria
//
//  Created by celine on 2026-07-01.
//

#pragma once
#include "../common/Common.h"
#include "../common/Spectrum.h"
#include "../transforms/Frame.h"
#include "../transforms/Warp.h"
#include "BsdfSample.h"
using namespace wst;

// reflectance factor even across a sphere
inline Spectrum lambertian_eval(Spectrum albedo, float3 wo, float3 wi) {
    if (!same_hemisphere(wo, wi)) return Spectrum(0.0);
    return albedo * InvPi; // albedo / pi = fr
}

// pdf of the cosine-weighted sample
// remember that this is importance sampling to cancel out the
// cosine in the original energy integral
// cancels the cosine and pi terms in main integrator loop
inline float lambertian_pdf(float3 wo, float3 wi) {
    if (!same_hemisphere(wo, wi)) return 0.0f;
    return square_to_cosine_hemisphere_pdf(abs(cos_theta(wi)));
}

inline BSDFSample lambertian_sample(Spectrum albedo, float3 wo, float2 u) {
    float3 wi = square_to_cosine_hemisphere(u);
    if (wo.z < 0.0f) wi.z = -wi.z;

    BSDFSample bs;
    bs.wi = wi;
    bs.f = lambertian_eval(albedo, wo, wi);
    bs.pdf = lambertian_pdf(wo, wi);
    bs.isDelta = false;
    return bs;
}
