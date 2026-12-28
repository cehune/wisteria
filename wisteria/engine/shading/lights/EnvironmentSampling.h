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
inline float cdf_probability(WST_DEVICE const float* cdf, uint_t i) {
    return i == 0 ? cdf[0] : cdf[i] - cdf[i - 1];
}

inline float env_pixel_pdf(WST_DEVICE const float* marginal,
                           WST_DEVICE const float* conditional,
                           uint_t width, uint_t height,
                           uint_t row, uint_t col, float v) {
    /* 
    PDF for selecting a pixel on the sphere from uv coords
    where each 'height level' disk of a sphere has the same amount of pixels
    for NEE
    */
    // probability to select that row and col
    float p_row = cdf_probability(marginal, row);
    float p_col = cdf_probability(conditional + row * width, col);

    // get pixel dimensions converted to a sphere
    float theta = float(Pi) * v;
    float pixel_height = float(Pi) / float(height);
    float pixel_width = 2.0f * float(Pi) / float(width) * sin(theta);

    // a pixel has no width at the poles, so avoid dividing by zero
    float pixel_area = pixel_height * pixel_width;
    return pixel_area > 0.0f ? p_row * p_col / pixel_area : 0.0f;
}

inline EnvSample env_sample(WST_DEVICE const float* marginal,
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
    uint_t row = sample_cdf(marginal, height, uPixel.y);
    WST_DEVICE const float* rowCdf = conditional + row * width;
    uint_t col = sample_cdf(rowCdf, width, uPixel.x);

    // point inside of pixel using jitter
    EnvSample s;
    s.uv.x = (float(col) + uJitter.x) / float(width);
    s.uv.y = (float(row) + uJitter.y) / float(height);

    // get true direction
    s.wi = equirect_uv_to_direction(s.uv);

    s.pdf = env_pixel_pdf(marginal, conditional, width, height, row, col, s.uv.y);
    return s;
}

inline float env_pdf(WST_DEVICE const float* marginal,
                     WST_DEVICE const float* conditional,
                     uint_t width, uint_t height,
                     float3 wi) {
    /* 
    PDF of selecting a given pixel based on the direction 
    for BSDF weighting
    */
    // direction to a point on the image
    float2 uv = direction_to_equirect_uv(wi);
    float u = uv.x - floor(uv.x);  // wrap around

    // point on the image to the pixel containing it
    uint_t col = uint_t(u * float(width));
    uint_t row = uint_t(uv.y * float(height));

    // a uv of exactly 1 would land one past the last pixel
    if (col >= width)  col = width - 1;
    if (row >= height) row = height - 1;

    return env_pixel_pdf(marginal, conditional, width, height, row, col, uv.y);
}