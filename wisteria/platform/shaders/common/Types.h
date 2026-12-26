//
//  Types.h
//  wisteria
//
//  Created by celine on 2026-07-01.
//

#pragma once
#include <metal_stdlib>
#include "../../../engine/shading/common/SharedTypes.h"

using namespace metal;

// we have engine/gpu/SharedTypes.h for simultaneous cpu and gpu types.
// this file is for GPU only types
struct VertexOut {
    float4 position [[position]];
    float4 normal;
    float2 uv;
    float4 tangent;
    float4 color;
};

struct TextureEntry {
    texture2d<float> tex;
};