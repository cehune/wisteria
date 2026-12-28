//
//  environmentSamplingTests.mm
//  wisteria
//

#import <XCTest/XCTest.h>
#include <vector>
#include "engine/shading/common/Cdf.h"
#include "engine/shading/lights/EnvironmentSampling.h"
#include "engine/shading/lights/EnvironmentWeights.h"
#include "../TestUtils.h"

@interface environmentSamplingTests : XCTestCase
@end

@implementation environmentSamplingTests

// The average of 1/pdf is the area of the sphere but only if pixels are really picked
// as often as the pdf claims.
- (void)testPdfMatchesSampling {
    std::vector<float> weights = {1, 1, 1, 5,
                                  3, 3, 6, 12};
    Distribution2D d = build_distribution_2d(weights, 4, 2);

    const int n = 16;
    double sum = 0.0;
    for (int i = 0; i < n * n * n; i++) {
        float a = (i % n + 0.5f) / n, b = (i / n % n + 0.5f) / n, c = (i / (n * n) + 0.5f) / n;
        EnvSample s = env_sample(d.marginal.data(), d.conditional.data(), 4, 2, f2(a, b), f2(a, c));
        sum += 1.0 / s.pdf;

        simd_float2 uv = direction_to_equirect_uv(s.wi);
        XCTAssertEqualWithAccuracy(uv.x, s.uv.x, 1e-4f);
        XCTAssertEqualWithAccuracy(uv.y, s.uv.y, 1e-4f);
    }
    XCTAssertEqualWithAccuracy(sum / (n * n * n), 4.0 * M_PI, 0.01);
}

// skip a black pixel and go next
- (void)testSkipsBlackPixel {
    std::vector<float> weights = {0, 1, 1, 1,
                                  1, 1, 1, 1};
    Distribution2D d = build_distribution_2d(weights, 4, 2);
    EnvSample s = env_sample(d.marginal.data(), d.conditional.data(), 4, 2, f2(0, 0), f2(0.5f, 0.5f));
    XCTAssertEqualWithAccuracy(s.uv.x, 0.375f, 1e-6f);
    XCTAssertEqualWithAccuracy(s.uv.y, 0.25f, 1e-6f);
}

// env_pdf and env_sample have the same pdf for a given direction
- (void)testEnvPdfMatchesEnvSample {
    std::vector<float> weights = {1, 1, 1, 5,
                                  3, 3, 6, 12};
    Distribution2D d = build_distribution_2d(weights, 4, 2);

    const int n = 16;
    for (int i = 0; i < n * n * n; i++) {
        float a = (i % n + 0.5f) / n, b = (i / n % n + 0.5f) / n, c = (i / (n * n) + 0.5f) / n;
        EnvSample s = env_sample(d.marginal.data(), d.conditional.data(), 4, 2, f2(a, b), f2(a, c));
        float pdf = env_pdf(d.marginal.data(), d.conditional.data(), 4, 2, s.wi);
        XCTAssertEqualWithAccuracy(pdf, s.pdf, 1e-3f * s.pdf);
    }
}

// a fully white image has a pdf of 1 / (area of the sphere) for every direction
- (void)testWhiteSkyPdfIsUniform {
    const uint32_t width = 8, height = 64;
    std::vector<float> rgba(4 * width * height, 1.0f);
    Distribution2D d = build_distribution_2d(hdri_env_weights(rgba, width, height), width, height);

    for (uint32_t row = 0; row < height; row++) {
        for (uint32_t col = 0; col < width; col++) {
            simd_float3 wi = equirect_uv_to_direction(f2((col + 0.5f) / width, (row + 0.5f) / height));
            float pdf = env_pdf(d.marginal.data(), d.conditional.data(), width, height, wi);
            XCTAssertEqualWithAccuracy(pdf, 1.0f / (4.0f * (float)M_PI), 1e-4f);
        }
    }
}

@end
