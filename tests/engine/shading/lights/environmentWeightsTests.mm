//
//  environmentWeightsTests.mm
//  wisteria
//
//  Created by celine on 2026-12-26.
//

#import <XCTest/XCTest.h>
#include <vector>
#include "engine/shading/lights/EnvironmentWeights.h"

@interface environmentWeightsTests : XCTestCase
@end

@implementation environmentWeightsTests

// 2 x 3 white sky with one green pixel. 
// Row centers sit at 30, 90 and 150 degrees
// sin(theta) is 0.5, 1, 0.5.
- (void)testHdriEnvWeights {
    std::vector<float> rgba = {1, 1, 1, 9,   1, 1, 1, 9,
                               1, 1, 1, 9,   0, 1, 0, 9,
                               1, 1, 1, 9,   1, 1, 1, 9};
                               // alpha 9 to show it doesn't affect anything
    std::vector<float> expected = {0.5f, 0.5f,
                                   1.0f, 0.7152f,
                                   0.5f, 0.5f};

    std::vector<float> weights = hdri_env_weights(rgba, 2, 3);
    XCTAssertEqual(weights.size(), expected.size());
    if (weights.size() != expected.size()) return;
    for (size_t i = 0; i < expected.size(); i++)
        XCTAssertEqualWithAccuracy(weights[i], expected[i], 1e-5f);
}

@end
