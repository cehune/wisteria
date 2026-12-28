//
//  toneMapTests.mm
//  wisteria
//
//  Created by celine on 2026-12-27.
//

#import <XCTest/XCTest.h>
#include "engine/shading/common/ToneMap.h"
#include "../TestUtils.h"

@interface toneMapTests : XCTestCase
@end

@implementation toneMapTests

// below the squeeze only the 0.04 offset is removed
- (void)testMidtonesKeepTheirColor {
    simd_float3 c = tone_map_neutral(f3(0.6f, 0.4f, 0.2f));
    XCTAssertEqualWithAccuracy(c.x, 0.56f, 1e-6f);
    XCTAssertEqualWithAccuracy(c.y, 0.36f, 1e-6f);
    XCTAssertEqualWithAccuracy(c.z, 0.16f, 1e-6f);
}

// brighter in should always be brighter out, and always displayable
- (void)testGreyIsIncreasingAndBelowOne {
    float prev = 0.0f;
    for (float x = 0.01f; x < 100.0f; x *= 1.1f) {
        float y = tone_map_neutral(f3(x, x, x)).x;
        XCTAssertGreaterThan(y, prev);
        XCTAssertLessThan(y, 1.0f);
        prev = y;
    }
}

- (void)testExposureIsInStops {
    XCTAssertEqualWithAccuracy(expose(f3(0.5f, 0.5f, 0.5f),  1.0f).x, 1.0f,  1e-6f);
    XCTAssertEqualWithAccuracy(expose(f3(0.5f, 0.5f, 0.5f), -1.0f).x, 0.25f, 1e-6f);
}

@end
