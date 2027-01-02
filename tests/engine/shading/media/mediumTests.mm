//
//  mediumTests.mm
//  wisteria
//
//  Created by celine on 2027-01-01.
//  Checks how much light survives travelling through a medium
//

#import <XCTest/XCTest.h>
#include "engine/shading/media/Medium.h"
#include "../TestUtils.h"

// same absorption as the absorb_slab preset
static const Medium kAbsorber = { .sigmaA = { 0.5f, 1.0f, 2.0f } };

@interface mediumTests : XCTestCase
@end

@implementation mediumTests

- (void)testNothingIsLostAtZeroDistance {
    simd_float3 T = absorption_transmittance(kAbsorber, 0.0f);
    XCTAssertEqual(T.x, 1.0f);
    XCTAssertEqual(T.y, 1.0f);
    XCTAssertEqual(T.z, 1.0f);
}

// e^-0.5, e^-1, e^-2
- (void)testMatchesBeerLambert {
    simd_float3 T = absorption_transmittance(kAbsorber, 1.0f);
    XCTAssertEqualWithAccuracy(T.x, 0.606531f, 1e-5f);
    XCTAssertEqualWithAccuracy(T.y, 0.367879f, 1e-5f);
    XCTAssertEqualWithAccuracy(T.z, 0.135335f, 1e-5f);
}

// fading over two segments is the same as fading once over the whole path
- (void)testSegmentsMultiply {
    simd_float3 split = absorption_transmittance(kAbsorber, 0.3f) * absorption_transmittance(kAbsorber, 1.1f);
    simd_float3 whole = absorption_transmittance(kAbsorber, 1.4f);
    XCTAssertEqualWithAccuracy(split.x, whole.x, 1e-5f);
    XCTAssertEqualWithAccuracy(split.y, whole.y, 1e-5f);
    XCTAssertEqualWithAccuracy(split.z, whole.z, 1e-5f);
}

@end
