//
//  EnvironmentWeights.h
//  wisteria
//
//  Created by celine on 2026-12-26.
//  How much each HDRI pixel should be sampled. cpu
//
#pragma once
#include <cmath>
#include <cstddef>
#include <span>
#include <vector>
#include "../common/Common.h"
#include "../common/Spectrum.h"

inline std::vector<float> hdri_env_weights(std::span<const float> rgba, size_t width, size_t height) {
    // assuming rgba is 4 * width * height
    std::vector<float> weights(width * height);

    for (size_t y = 0; y < height; y++) {
        // theta is the angle from straight up to the center of this row
        // sin(theta) is the radius of this row's ring on the unit sphere, and
        // scales the weight by how much of the sphere the row covers.
        float theta = float(Pi) * (float(y) + 0.5f) / float(height);
        float sinTheta = std::sin(theta);

        for (size_t x = 0; x < width; x++) {
            size_t pixel = y * width + x;
            size_t i = 4 * pixel;  // rgba is 4 floats
            weights[pixel] = luminance(simd_make_float3(rgba[i], rgba[i + 1], rgba[i + 2])) * sinTheta;
        }
    }
    return weights;
}
