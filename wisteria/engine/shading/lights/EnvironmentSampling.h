//
//  EnvironmentSampling.h
//  wisteria
//
//  Created by celine on 2026-12-26.
//
#pragma once
#include "../common/Common.h"
#include "../transforms/Spherical.h"
#include "../transforms/Warp.h"
using namespace wst;

struct EnvSample { float3 wi; float2 uv; float pdf; };

// since cdf is cumsum of weights, just undo the cumsum
inline float cdfProbability(WST_DEVICE const float* cdf, uint_t i) {
    return i == 0 ? cdf[0] : cdf[i] - cdf[i - 1];
}

inline EnvSample envSample(WST_DEVICE const float* marginal,
                           WST_DEVICE const float* conditional,
                           uint_t width, uint_t height,
                           float2 uPixel, float2 uJitter) {
    /*
    Importance samples a direction from an equirectangular environment map.
    Picks a pixel with probability proportional to its weight 
    then a uniformly random point inside that pixel.
    
    marginal     CDF over all rows
    conditional  in-row cdfs with entries for each pixel
    uPixel       Uniform random numbers in [0, 1)^2 that pick the pixel
    uJitter      Uniform random numbers in [0, 1)^2 that pick the point inside it

    wi is sampled direction toward env, uv is a matching point on the map
    */
    uint_t row = sampleCdf(marginal, height, uPixel.y);
    WST_DEVICE const float* rowCdf = conditional + row * width;
    uint_t col = sampleCdf(rowCdf, width, uPixel.x);

    // point inside of pixel using jitter
    EnvSample s;
    s.uv.x = (float(col) + uJitter.x) / float(width);
    s.uv.y = (float(row) + uJitter.y) / float(height);

    // get true direction
    s.wi = equirectUvToDirection(s.uv);

    // get pdf, based on change of variables from uv to sphere
    // pdf(uv) is the weight, then the scale is based on spherical area
    float pixelProb = cdfProbability(marginal, row) * cdfProbability(rowCdf, col);
    float sinTheta = sin(float(Pi) * s.uv.y);
    float pixelSolidAngle = (2.0f * float(Pi) / float(width))
                          * (float(Pi) / float(height)) * sinTheta;
    s.pdf = pixelSolidAngle > 0.0f ? pixelProb / pixelSolidAngle : 0.0f;
    return s;
}
