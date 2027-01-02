//
//  Medium.h
//  wisteria
//
//  Created by celine on 2027-01-01.
//  calculations for mediums
#pragma once
#include "../common/SharedTypes.h"
using namespace wst;

inline float3 absorption_transmittance(Medium m, float d) {
    // amount of light surviving after traveling some distance in an object
    return exp(-m.sigmaA * d);
}