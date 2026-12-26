//
//  environmentSamplingTests.mm
//  wisteria
//

#import <XCTest/XCTest.h>
#include <vector>
#include "engine/shading/common/Cdf.h"
#include "engine/shading/lights/EnvironmentSampling.h"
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
        EnvSample s = envSample(d.marginal.data(), d.conditional.data(), 4, 2, f2(a, b), f2(a, c));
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
    EnvSample s = envSample(d.marginal.data(), d.conditional.data(), 4, 2, f2(0, 0), f2(0.5f, 0.5f));
    XCTAssertEqualWithAccuracy(s.uv.x, 0.375f, 1e-6f);
    XCTAssertEqualWithAccuracy(s.uv.y, 0.25f, 1e-6f);
}

@end
