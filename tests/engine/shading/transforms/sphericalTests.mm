//
//  sphericalTests.mm
//  wisteria
//

#import <XCTest/XCTest.h>
#include "engine/shading/transforms/Spherical.h"
#include "../TestUtils.h"

@interface sphericalTests : XCTestCase
@end

@implementation sphericalTests

// Turning right (-z -> +x -> +z) moves right across the image
- (void)testHorizonDirections {
    simd_float2 forward = direction_to_equirect_uv(f3(0, 0, -1));
    simd_float2 right   = direction_to_equirect_uv(f3(1, 0, 0));
    simd_float2 back    = direction_to_equirect_uv(f3(0, 0, 1));

    XCTAssertEqualWithAccuracy(forward.x, 0.25f, 1e-5f);
    XCTAssertEqualWithAccuracy(right.x,   0.50f, 1e-5f);
    XCTAssertEqualWithAccuracy(back.x,    0.75f, 1e-5f);
    XCTAssertEqualWithAccuracy(right.y,   0.50f, 1e-5f);
}

// up in the direction should reach the top of the image and versa vice
- (void)testPoles {
    XCTAssertEqualWithAccuracy(direction_to_equirect_uv(f3(0, 1, 0)).y,  0.0f, 1e-5f);
    XCTAssertEqualWithAccuracy(direction_to_equirect_uv(f3(0, -1, 0)).y, 1.0f, 1e-5f);
}

@end
