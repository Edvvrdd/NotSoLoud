#pragma once

// ============================================================================
// NotSoLoud — Unified Per-Voice 3-Band Attenuation EQ (src/dsp/UnifiedAttenuationEQ.h)
// ============================================================================
// PURPOSE:
// - Combines three acoustic phenomena into ONE lightweight per-voice 3-band EQ
//   (Low / Mid / High) instead of stacking separate distance, air, and occlusion
//   filter chains:
//     1. Geometric distance attenuation (with optional dual-origin 2.5D listener)
//     2. Atmospheric / humidity high-frequency air absorption
//     3. Wall / portal occlusion + decoupled `simulatedDb` low-end bleed
//
// REAL-TIME SAFETY:
// - Runs per spatialized voice on the AUDIO THREAD inside `SpatialSystem::ProcessSpatialVoice`.
// - Fixed-size filter state (e.g., 2x biquad/SVF shelves: Low-Shelf + High-Shelf,
//   plus overall Mid/broadband gain). ZERO allocations, ZERO locks.
// ============================================================================

namespace nsl {

// ----------------------------------------------------------------------------
// Input Acoustic Parameters & Filter State
// ----------------------------------------------------------------------------
/*
struct UnifiedEQInputs:
    - float distanceMeters;      // Effective acoustic path distance (direct or portal A*)
    - float humidity;            // [0.0 .. 1.0] ambient air humidity / temperature factor
    - float occlusionFactor;     // [0.0 = clear line-of-sight .. 1.0 = fully occluded]
    - float simulatedDb;         // Physical source SPL (DECOUPLED from dry playbackGain)

struct UnifiedEQBandGains:
    - float lowGainDb;           // Low band (< ~250 Hz): preserves bass bleed for high simulatedDb
    - float midGainDb;           // Mid band (~250 Hz - 4 kHz): primary wall/portal attenuation
    - float highGainDb;          // High band (> ~4 kHz): air absorption + heavy occlusion roll-off

struct UnifiedAttenuationEQState:
    // Fixed-size SVF or transposed direct-form-II biquad state (mono per voice):
    - float lowShelfState[2];
    - float highShelfState[2];
    // One-pole parameter smoothers to prevent zipper noise on fast emitter motion:
    - UnifiedEQBandGains currentGains;
    - UnifiedEQBandGains targetGains;
*/

// ----------------------------------------------------------------------------
// Coefficient Mapping & Processing Pseudocode (AUDIO THREAD)
// ----------------------------------------------------------------------------
/*
void ComputeTargetBandGains(const UnifiedEQInputs& in, UnifiedEQBandGains& out):
    1. Air Absorption (Distance + Humidity):
       - High frequencies attenuate proportionally to `distanceMeters` and air
         absorption coefficient derived from `humidity`.
    2. Occlusion + Decoupled `simulatedDb` Bleed:
       - Map `simulatedDb` through perceptual curve -> `bleedFactor`.
       - Highs roll off steeply with `occlusionFactor`.
       - Mids attenuate moderately with `occlusionFactor`.
       - Lows attenuate less when `simulatedDb` is high (e.g., heavy bass / explosions
         still rumble through walls even if dry `playbackGain` is turned down).
    3. Combine contributions into final clamped `lowGainDb`, `midGainDb`, `highGainDb`.

void ProcessBlock(float* monoSamples, uint32_t frameCount, UnifiedAttenuationEQState& state):
    1. Smooth `currentGains` toward `targetGains` (per-block or sub-block).
    2. Update Low-Shelf (~250 Hz) and High-Shelf (~4 kHz) filter coefficients.
    3. Process `monoSamples[0 .. frameCount)` in-place (flush denormals to zero).
*/

} // namespace nsl
