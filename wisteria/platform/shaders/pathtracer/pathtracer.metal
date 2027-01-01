//
//  pathtracer.metal
//  wisteria
//
//  Created by celine on 2026-03-31.
//

#include <metal_stdlib>
#include <metal_raytracing>
#include "../common/Types.h"
#include "../../../engine/shading/common/SharedTypes.h"
#include "../../../engine/shading/common/Spectrum.h"
#include "../../../engine/shading/common/ToneMap.h"
#include "../../../engine/shading/transforms/Frame.h"
#include "../../../engine/shading/transforms/Spherical.h"
#include "../../../engine/shading/lights/EnvironmentSampling.h"
#include "../../../engine/shading/bxdf/Bsdf.h"
#include "../common/Sampler/IndependentSampler.h"
#include "../common/Light.h"
#include "../../../engine/shading/estimator/Estimator.h"
#include "../../../engine/shading/common/Sampling.h"

using namespace metal;
using namespace raytracing;

// Direct-lighting strategy toggle — flip to validate one against another.
// INTEGRATOR_MIS | INTEGRATOR_NEE | INTEGRATOR_BSDF
constant int kIntegratorMode = INTEGRATOR_MIS;

// Russian Roulette, if kminRRDepth is less then we die
constant uint kMaxDepth   = 32;
constant uint kMinRRDepth = 3;

// Display brightness for tonemapping
// TODO: make this adjustable at runtime
constant float kExposure = 0.0f;

// Constant environment light
inline Spectrum env_radiance(float radiance) {
    return Spectrum(radiance);
}

// HDRI environment light. Nearest, because env_sample picks whole pixels by their own brightness
inline Spectrum env_radiance(texture2d<float, access::sample> envTex, float2 uv) {
    constexpr sampler skySampler(filter::nearest, s_address::repeat, t_address::clamp_to_edge);
    return envTex.sample(skySampler, uv, level(0)).rgb;
}

// linear HDR -> sRGB for the 8-bit display target, not affecting the accumulation buffer!!!
// expects a tone mapped color
inline float3 linear_to_srgb(float3 c) {
    c = clamp(c, 0.0f, 1.0f);
    float3 lo = c * 12.92f;
    float3 hi = 1.055f * pow(c, 1.0f / 2.4f) - 0.055f;
    return select(lo, hi, c > 0.0031308f);
}

kernel void raytrace_kernel(
    texture2d<float, access::write>       outTex       [[texture(0)]],
    texture2d<float, access::read_write>  accumTex     [[texture(1)]],
    texture2d<float, access::read_write>  moment2Tex   [[texture(2)]],
    texture2d<float, access::sample>      envTex       [[texture(3)]],
    const device Vertex*                  vertices     [[buffer(0)]],
    const device uint*                    indices      [[buffer(1)]],
    constant CameraUniformsPT&            cam          [[buffer(3)]],
    constant uint&                        sampleCount  [[buffer(4)]],
    instance_acceleration_structure       accel        [[buffer(5)]],
    const device InstanceData*            instanceData [[buffer(6)]],
    const device Material*                materials    [[buffer(7)]],
    const device TextureEntry*            textures     [[buffer(8)]],
    const device Light*                   lights       [[buffer(9)]],
    constant uint&                        numLights    [[buffer(10)]],
    constant float&                       uniformSkyRadiance [[buffer(11)]],
    const device float*                   envMarginal    [[buffer(12)]],
    const device float*                   envConditional [[buffer(13)]],
    const device Medium*                  media [[buffer(14)]],
    uint2                                 gid          [[thread_position_in_grid]])
{
    uint W = outTex.get_width();
    uint H = outTex.get_height();

    // per-(pixel, sample) RNG; jitter the primary ray for anti-aliasing
    IndependentSampler rng = make_sampler(gid, sampleCount);
    float2 uv  = (float2(gid) + next_2d(rng)) / float2(W, H);
    float2 ndc = uv * 2.0f - 1.0f;

    float aspect = float(W) / float(H);
    float halfH  = tan(cam.fov * 0.5f);

    ray r;
    r.origin       = cam.origin;
    r.direction    = normalize(cam.forward
                             + cam.right * (ndc.x * aspect * halfH)
                             + cam.up    * (-ndc.y * halfH));
    r.min_distance = 1e-4f;
    r.max_distance = INFINITY;

    // --- unidirectional path tracer ---
    // NEE + BSDF sampling combined with MIS (see kIntegratorMode), materials and
    // lights read from the per-instance buffers, Russian-roulette termination.
    Spectrum throughput = Spectrum(1.0f);
    Spectrum L          = Spectrum(0.0f);
    intersector<triangle_data, instancing> isect;

    // hdri cdf buffers
    bool hasEnvMap = !is_null_texture(envTex);
    uint envW = hasEnvMap ? envTex.get_width()  : 0u;
    uint envH = hasEnvMap ? envTex.get_height() : 0u;

    // MIS carry-state across bounces
    float  bsdfPdf        = 1.0f;        // solid-angle pdf of the bsdf sample that made ray r
    bool   specularBounce = true;        // camera ray: NEE can't have sampled it
    float3 prevP          = cam.origin;  // vertex that shot r (ref point for emitter-hit pdf)

    for (uint depth = 0; depth < kMaxDepth; ++depth) {
        auto hit = isect.intersect(r, accel);
        if (hit.type != intersection_type::triangle) {
            // TODO: separate background HDRI for camera rays (depth == 0)
            Spectrum sky = env_radiance(uniformSkyRadiance);
            float    w   = 1.0f;   // the constant sky has no NEE, so it keeps full weight
            if (hasEnvMap) {
                sky = env_radiance(envTex, direction_to_equirect_uv(r.direction));
                // weighted against the NEE that targeted the sky from the previous vertex
                if (!specularBounce) {
                    float pEnv = env_pdf(envMarginal, envConditional, envW, envH, r.direction);
                    w = mis_weight(bsdfPdf, pEnv, STRATEGY_BSDF, kIntegratorMode);
                }
            }
            L += throughput * sky * w;
            break;
        }

        // triangle -> interpolated world shading normal + this instance's material
        InstanceData inst = instanceData[hit.instance_id];
        Material     mat  = materials[inst.materialID];
        uint base = inst.indexOffset + hit.primitive_id * 3;
        Vertex vA = vertices[indices[base + 0]];
        Vertex vB = vertices[indices[base + 1]];
        Vertex vC = vertices[indices[base + 2]];
        float2 bc = hit.triangle_barycentric_coord;
        float  wA = 1.0f - bc.x - bc.y, wB = bc.x, wC = bc.y;
        
        // textures
        float2 hitUV = wA * vA.uv + wB * vB.uv + wC * vC.uv;
        if (mat.baseColorTex >= 0) {
            constexpr sampler texSampler(filter::linear, address::repeat);
            mat.albedo *= textures[mat.baseColorTex].tex.sample(texSampler, hitUV, level(0)).rgb;
        }
        
        float3   nObj = normalize(wA * vA.normal.xyz + wB * vB.normal.xyz + wC * vC.normal.xyz);
        float4x4 o2w  = inst.transform;
        float3   ns   = normalize(float3x3(o2w[0].xyz, o2w[1].xyz, o2w[2].xyz) * nObj);

        float3 hitP = r.origin + r.direction * hit.distance;
        float3 woW  = -r.direction;

        // emitter hit: count at every depth, MIS-weighted against the NEE that targeted
        // this light from the previous vertex (camera / post-specular = full weight)
        if (inst.lightID >= 0) {
            float3 pA = (o2w * vA.position).xyz;
            float3 pB = (o2w * vB.position).xyz;
            float3 pC = (o2w * vC.position).xyz;
            float3 gN = normalize(cross(pB - pA, pC - pA));
            Light  lt = lights[inst.lightID];
            if (lt.twoSided != 0 || dot(gN, woW) > 0.0f) {
                float w = 1.0f;
                if (!specularBounce) {
                    uint  numTri = inst.indexCount / 3u;
                    float pLight = area_light_pdf(pA, pB, pC, prevP, hitP, float(numTri)) / float(numLights);
                    w = mis_weight(bsdfPdf, pLight, STRATEGY_BSDF, kIntegratorMode);
                }
                L += throughput * lt.radiance * w;
            }
        }

        // Face the viewer (two-sided) but not for dieletrics

        // shading frame + local outgoing direction
        Frame  frame = Frame::fromNormal(ns);
        float3 wo    = frame.toLocal(woW);

        // --- NEE: sample one light, add direct contribution if unoccluded ---
        // Skipped entirely for a delta material: it has zero probability of matching any
        // light-sampled direction, so bsdf_eval/bsdf_pdf would just return 0 anyway --
        // this avoids the wasted shadow ray.
        if (!bsdf_is_delta(mat) && numLights > 0) {
            uint         li    = min(uint(next_1d(rng) * float(numLights)), numLights - 1u);
            Light        lt    = lights[li];
            InstanceData lInst = instanceData[lt.instanceID];

            LightSample ls = light_sample_Li(lt, lInst, numLights, hitP,
                                             next_1d(rng), next_2d(rng),
                                             vertices, indices);

            if (ls.pdf > 0.0f && !is_black(ls.Li)) {
                // Offset onto the side the shadow ray actually leaves from.
                float3 sOffN = (dot(ls.wi, ns) > 0.0f) ? ns : -ns;

                ray shadowRay;
                shadowRay.origin       = hitP + sOffN * 1e-3f;
                shadowRay.direction    = ls.wi;
                shadowRay.min_distance = 1e-4f;
                shadowRay.max_distance = ls.dist - 1e-3f;

                intersector<triangle_data, instancing> shadowIsect;
                shadowIsect.accept_any_intersection(true);
                auto shadowHit = shadowIsect.intersect(shadowRay, accel);

                if (shadowHit.type == intersection_type::none) {
                    float3   wiL   = frame.toLocal(ls.wi);
                    Spectrum f     = bsdf_eval(mat, wo, wiL);
                    float    cosL  = abs(cos_theta(wiL));
                    float    pBsdf = bsdf_pdf(mat, wo, wiL);         // bsdf pdf for the light direction
                    float    w     = mis_weight(ls.pdf, pBsdf, STRATEGY_LIGHT, kIntegratorMode);
                    L += throughput * f * ls.Li * cosL / ls.pdf * w;
                }
            }
        }

        // --- NEE: aim a second shadow ray at the HDRI ---
        if (!bsdf_is_delta(mat) && hasEnvMap) {
            float2    uPixel  = next_2d(rng);
            float2    uJitter = next_2d(rng);
            EnvSample es = env_sample(envMarginal, envConditional, envW, envH, uPixel, uJitter);

            float3   wiL = frame.toLocal(es.wi);
            Spectrum f   = bsdf_eval(mat, wo, wiL);

            if (es.pdf > 0.0f && !is_black(f)) {
                float3 sOffN = (dot(es.wi, ns) > 0.0f) ? ns : -ns;

                ray shadowRay;
                shadowRay.origin       = hitP + sOffN * 1e-3f;
                shadowRay.direction    = es.wi;
                shadowRay.min_distance = 1e-4f;
                shadowRay.max_distance = INFINITY;   // the sky is behind everything

                intersector<triangle_data, instancing> shadowIsect;
                shadowIsect.accept_any_intersection(true);
                auto shadowHit = shadowIsect.intersect(shadowRay, accel);

                if (shadowHit.type == intersection_type::none) {
                    Spectrum sky   = env_radiance(envTex, es.uv);
                    float    pBsdf = bsdf_pdf(mat, wo, wiL);
                    float    w     = mis_weight(es.pdf, pBsdf, STRATEGY_LIGHT, kIntegratorMode);
                    L += throughput * f * sky * abs(cos_theta(wiL)) / es.pdf * w;
                }
            }
        }

        // sample the BSDF for the next bounce
        BSDFSample bs = bsdf_sample(mat, wo, next_2d(rng), next_1d(rng));
        if (bs.pdf <= 0.0f) break;

        // throughput *= f * cos / pdf   ( == albedo for a Lambertian )
        throughput *= bs.f * abs(cos_theta(bs.wi)) / bs.pdf;

        // Russian Roulette
        // Clamped to [0, 0.95]: a dielectric's eta^2 radiance compression can push
        // throughput above 1 (q > 1 is not a probability), and capping below 1
        // guarantees every path eventually terminates instead of relying on kMaxDepth.
        if (depth >= kMinRRDepth) {
            float q = min(max(throughput.x, max(throughput.y, throughput.z)), 0.95f);
            if (!(q > 0.0f) || next_1d(rng) >= q) break;
            throughput /= q;
        }

        // carry MIS state for the next iteration's emitter-hit weight
        bsdfPdf        = bs.pdf;      // solid-angle pdf (or lobe-selection probability if delta)
        specularBounce = bs.isDelta;  // delta lobes get full weight on the next emitter hit
        prevP          = hitP;        // ref point for the next emitter-hit pdf

        // continuation ray, nudged off the surface to avoid self-intersection.
        float3 wiW = frame.toWorld(bs.wi);
        r.origin       = hitP + (dot(wiW, ns) > 0.0f ? ns : -ns) * 1e-3f;
        r.direction    = wiW;
        r.min_distance = 1e-4f;
        r.max_distance = INFINITY;
    }

    // cumulative moving average across accumulated samples
    EstimatorPixelState est;

    if (sampleCount == 0u) { // first sample
        est = estimator_init(L);
    } else {
        float4 prevAccum = accumTex.read(gid);
        float  prevM2    = moment2Tex.read(gid).r;
        est = estimator_update(EstimatorPixelState{ prevAccum.rgb, prevAccum.a, prevM2 }, L);
    }
    accumTex.write(float4(est.mu, est.n), gid);            // linear HDR — keep accumulation linear
    moment2Tex.write(float4(est.m2), gid);                 // second moment of luminance
    float3 display = tone_map_neutral(expose(est.mu, kExposure));
    outTex.write(float4(linear_to_srgb(display), 1.0f), gid);  // encoded copy for display
}
