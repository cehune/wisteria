//
//  Cdf.h
//  wisteria
//
//  Created by celine on 2026-12-26.
//
//  cdfs general file
#pragma once
#include <cassert>
#include <cstddef>
#include <span>
#include <vector>

// 1D cdf based on a sequence of weights
inline double build_cdf(std::span<const float> weights, std::span<float> out) {
    assert(weights.size() == out.size());
    const size_t n = weights.size();

    double total = 0.0;
    for (float w : weights) total += w;

    double running = 0.0;
    for (size_t i = 0; i < n; i++) {
        running += weights[i];
        out[i] = total > 0.0 ? float(running / total)
                             : float(i + 1) / float(n);  // all zero: uniform
    }
    return total;
}

// following pbrts pattern of naming
struct Distribution2D {
    // TODO: nothing reads width/height yet maybe remove later
    size_t width = 0;
    size_t height = 0;
    std::vector<float> conditional;   // width * height of cdfs per row
    std::vector<float> marginal;      // height, CDF over the row totals
};

inline Distribution2D build_distribution_2d(std::span<const float> weights,
                                     size_t width, size_t height) {
    assert(weights.size() == width * height);

    Distribution2D d;
    d.width = width;
    d.height = height;
    d.conditional.resize(width * height);
    d.marginal.resize(height);

    std::span<float> conditional(d.conditional);
    std::vector<float> rowTotals(height);
    // get conditional cdfs within each row
    for (size_t y = 0; y < height; y++) {
        rowTotals[y] = float(build_cdf(weights.subspan(y * width, width),
                                       conditional.subspan(y * width, width)));
    }

    // get cdfs over all rows
    build_cdf(rowTotals, d.marginal);
    return d;
}

