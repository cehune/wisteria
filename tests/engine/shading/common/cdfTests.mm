//
//  cdfTests.mm
//  wisteria
//

#import <XCTest/XCTest.h>
#include <vector>
#include "engine/shading/common/Cdf.h"

@interface cdfTests : XCTestCase
@end

@implementation cdfTests

- (void)expect:(const std::vector<float>&)actual toEqual:(const std::vector<float>&)expected {
    XCTAssertEqual(actual.size(), expected.size());
    if (actual.size() != expected.size()) return;
    for (size_t i = 0; i < expected.size(); i++)
        XCTAssertEqualWithAccuracy(actual[i], expected[i], 1e-6f);
}

// test a small 2D distribution
- (void)testKnownGrid {
    std::vector<float> weights     = {1, 1, 1, 7,
                                      1, 1, 1, 1};
    std::vector<float> conditional = {0.1f,  0.2f, 0.3f,  1.0f,
                                      0.25f, 0.5f, 0.75f, 1.0f};
    std::vector<float> marginal    = {10.0f / 14.0f, 1.0f};

    Distribution2D d = build_distribution_2d(weights, 4, 2);
    [self expect:d.conditional toEqual:conditional];
    [self expect:d.marginal toEqual:marginal];
}

// fully black texels should be ignored
- (void)testBlackRow {
    std::vector<float> weights     = {0, 0, 0, 0,
                                      1, 1, 1, 1};
    std::vector<float> conditional = {0.25f, 0.5f, 0.75f, 1.0f,
                                      0.25f, 0.5f, 0.75f, 1.0f};
    std::vector<float> marginal    = {0.0f, 1.0f};

    Distribution2D d = build_distribution_2d(weights, 4, 2);
    [self expect:d.conditional toEqual:conditional];
    [self expect:d.marginal toEqual:marginal];
}

@end
