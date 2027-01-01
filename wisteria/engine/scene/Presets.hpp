//
//  Presets.hpp
//  wisteria
//
//  Created by celine on 2027-01-01.
//  Values MTL can't carry, keyed by exact material name.
//

#pragma once
#include <simd/simd.h>
#include <string>
#include <unordered_map>
#include "engine/shading/common/SharedTypes.h"

// rgb IOR, usingstandard measured references
inline const std::unordered_map<std::string, ConductorIOR> conductorPresets = {
    { "gold",     { .eta = { 0.143f, 0.375f, 1.442f }, .k = { 3.983f, 2.386f, 1.603f } } },
    { "silver",   { .eta = { 0.155f, 0.116f, 0.138f }, .k = { 4.820f, 3.120f, 2.140f } } },
    { "copper",   { .eta = { 0.200f, 0.924f, 1.102f }, .k = { 3.910f, 2.450f, 2.140f } } },
    { "aluminum", { .eta = { 1.345f, 0.965f, 0.617f }, .k = { 7.470f, 6.400f, 5.300f } } },
};

// mediums using world units
inline const std::unordered_map<std::string, Medium> mediumPresets = {
    { "absorb_slab", { .sigmaA = { 0.5f, 1.0f, 2.0f } } },
    { "furnace",     { .sigmaS = { 2.0f, 5.0f, 10.0f } } },
    { "thick_slab",  { .sigmaA = { 5.0f, 1.0f, 0.1f }, .sigmaS = { 5.0f, 9.0f, 9.9f } } },
};
