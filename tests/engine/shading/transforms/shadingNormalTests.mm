//
//  shadingNormalTests.mm
//  wisteria
//
//  Created by celine on 2027-01-02.
//  Checks that bent normals agree with the real surface, and good ones are left alone
//

#import <XCTest/XCTest.h>
#include "engine/shading/transforms/ShadingNormal.h"
#include "../TestUtils.h"

// ns is tilted 20 degrees off the real normal
static const simd_float3 kNg = { 0.0f, 0.0f, 1.0f };
static const simd_float3 kNs = { 0.342020f, 0.0f, 0.939693f };

// 10 degrees above the real surface, but below the one ns describes
static const simd_float3 kSkimming = { -0.984808f, 0.0f, 0.173648f };

@interface shadingNormalTests : XCTestCase
@end

@implementation shadingNormalTests

- (void)testGoodNormalIsUnchanged {
    simd_float3 n = bend_shading_normal(kNs, kNg, f3(0, 0, 1));
    XCTAssertEqualWithAccuracy(simd_length(n - kNs), 0.0f, 1e-6f);
}

- (void)testBadNormalIsFixed {
    XCTAssertLessThan(simd_dot(kSkimming, kNs), 0.0f);   // starts on the wrong side

    simd_float3 n = bend_shading_normal(kNs, kNg, kSkimming);
    simd_float3 r = simd_reflect(-kSkimming, n);
    XCTAssertGreaterThan(simd_dot(kSkimming, n), 0.0f);
    XCTAssertGreaterThan(simd_dot(r, kNg), 0.0f);
}

// seen from inside, the same bend applies and the normal still points out
- (void)testInsideMatchesOutside {
    simd_float3 outside = bend_shading_normal( kNs,  kNg, kSkimming);
    simd_float3 inside  = bend_shading_normal(-kNs, -kNg, kSkimming);
    XCTAssertEqualWithAccuracy(simd_length(outside + inside), 0.0f, 1e-6f);
}

@end
