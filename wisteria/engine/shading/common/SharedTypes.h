//
//  SharedTypes.h
//  wisteria
//
//  Created by celine on 2026-07-01.
//

#pragma once
#include "Common.h"

// shading payload for accel buffers
struct InstanceData {
    wst::uint_t   indexOffset;
    wst::uint_t   materialID;
    wst::int_t    lightID;
    wst::uint_t   indexCount;   // # indices in this mesh's slice (triangles = indexCount / 3)
    wst::float4x4 transform;    // model matrix
}; // sizeof = 80

enum MaterialType : wst::uint_t {
    MATERIAL_LAMBERTIAN = 0,
    MATERIAL_CONDUCTOR  = 1,
    MATERIAL_DIELECTRIC = 2,
};

// per materials exclude or handle differently ie albedo is fallback in conductence
struct Material {
    wst::uint_t type;            // MaterialType
    wst::float3 albedo;          
    float       roughness;
    float       eta;             // dialectric ior
    wst::float3 conductorEta;    // conductor real part
    wst::float3 conductorK;      // conductor extinction coefficient
    wst::uint_t hasComplexIOR;   // conductor choose fresnel or schlick
    wst::int_t baseColorTex;
    wst::int_t mediumID;         // interior Medium, -1 = none
}; // sizeof = 96

//medium
struct Medium {
    wst::float3 sigmaA;   // absorption
    wst::float3 sigmaS;   // scattering
}; // sizeof = 48

struct ConductorIOR {
    simd_float3 eta;   // real part index of refraction
    simd_float3 k;     // extinction coefficient
};
struct CameraUniformsPT {
    wst::float3 origin;
    wst::float3 forward;
    wst::float3 up;
    wst::float3 right;
    float       fov;
};

// We don't actually need the model matrix, thats stored per mesh
struct CameraUniformsRaster {
    wst::float4x4 viewProjection;
};

// vertex element
struct Vertex {
    wst::float4 position;
    wst::float4 normal;
    wst::float2 uv;
    wst::float4 tangent;
    wst::float4 color;
};

enum LightType : wst::uint_t {
    LIGHT_AREA = 0,
    LIGHT_ENVIRONMENT = 1,
    LIGHT_POINT = 2,
    LIGHT_DIRECTIONAL = 3,
};

struct Light {
    wst::float3 radiance;    // Le (area/env) or intensity (point/dir)
    wst::uint_t type;        // LightType
    wst::uint_t instanceID; 
    wst::uint_t twoSided;
    wst::uint_t flags;       // isDelta, isInfinite
    wst::float3 posOrDir;    // POINT: world position  DIRECTIONAL: direction  ENV: unused
}; // sizeof = 48
