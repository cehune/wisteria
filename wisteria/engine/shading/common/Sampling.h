//
//  Sampling.h
//  wisteria
//
//  Created by celine on 2026-07-02.
//
//  The lot for MIS!!!  Pure float logic

#pragma once

// Veaches power heuristic
inline float power_heuristic(float pdfA, float pdfB) {
    float a2 = pdfA * pdfA, b2 = pdfB * pdfB;
    float d  = a2 + b2;
    return d > 0.0f ? a2 / d : 0.0f;
}

// nee, path tracing only, or both
enum IntegratorMode : int { INTEGRATOR_NEE = 0, INTEGRATOR_BSDF = 1, INTEGRATOR_MIS = 2 };

// Which strategy produced a direct-lighting term.
enum LightStrategy : int { STRATEGY_LIGHT = 0, STRATEGY_BSDF = 1 };

// Weight for a direct-lighting term drawn from the `strategy`
inline float mis_weight(float pSelf, float pOther, int strategy, int mode) {
    if (mode == INTEGRATOR_MIS) return power_heuristic(pSelf, pOther);
    bool active = (mode == INTEGRATOR_NEE  && strategy == STRATEGY_LIGHT)
               || (mode == INTEGRATOR_BSDF && strategy == STRATEGY_BSDF);
    return active ? 1.0f : 0.0f;
}
