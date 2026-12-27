#pragma once

// ============================================================================
// NotSoLoud — Randomized Equal-Power Loop-Point Jumping (src/dsp/RandomLoopPoint.h)
// ============================================================================
// PURPOSE:
// - Eliminates audible periodic repetition on continuous ambient/texture loops
//   (wind, rain, fire, crowd beds, engine hums) without requiring huge multi-minute
//   `.ogg` assets.
//
// REAL-TIME SAFETY:
// - Runs on the AUDIO THREAD inside voice PCM pull (`AudioThread::DataCallback`).
// - Uses a deterministic, allocation-free PRNG (e.g., xorshift32 / PCG32) and
//   a pre-allocated crossfade scratch buffer—ZERO heap allocations or locks.
// ============================================================================

namespace nsl {

// ----------------------------------------------------------------------------
// Parameters & State (Pre-Allocated Per Looping Texture Voice)
// ----------------------------------------------------------------------------
/*
struct RandomLoopPointParams:
    - uint64_t loopRegionStartFrame;  // Start of safe loopable texture region
    - uint64_t loopRegionEndFrame;    // End of safe loopable texture region
    - uint32_t minSegmentFrames;      // Minimum playback frames before jumping
    - uint32_t maxSegmentFrames;      // Maximum playback frames before jumping
    - uint32_t crossfadeFrames;       // Equal-power crossfade window (e.g., 512-4096 frames)

struct RandomLoopPointState:
    - uint64_t primaryCursor;         // Current read position in PCM buffer / stream
    - uint64_t secondaryCursor;       // Target jump position during active crossfade
    - uint32_t framesUntilNextJump;   // Countdown to trigger next randomized jump
    - uint32_t crossfadeRemaining;    // > 0 while blending primary -> secondary
    - uint32_t prngState;             // Per-voice fast PRNG seed (no std::random / mutex)
*/

// ----------------------------------------------------------------------------
// Algorithm Pseudocode (AUDIO THREAD)
// ----------------------------------------------------------------------------
/*
void ProcessRandomLoopBlock(pcmSource, outBuf, frameCount, params, state):
    1. If `framesUntilNextJump == 0` and not currently crossfading:
       - Pick a new random `secondaryCursor` inside
         [loopRegionStartFrame, loopRegionEndFrame - crossfadeFrames].
       - Enforce a minimum jump distance from `primaryCursor` so we don't land
         on the same phase / create comb filtering.
       - Set `crossfadeRemaining = params.crossfadeFrames`.

    2. While `framesRemaining > 0`:
       - If `crossfadeRemaining > 0`:
           * Pull samples from both `primaryCursor` (A) and `secondaryCursor` (B).
           * Compute normalized blend t in [0, 1] across `crossfadeFrames`.
           * Apply equal-power gains:
               gainA = cos(t * PI * 0.5f)
               gainB = sin(t * PI * 0.5f)
             (preserves constant perceived loudness across uncorrelated textures).
           * Write `A * gainA + B * gainB` to `outBuf`.
           * When `crossfadeRemaining` hits 0:
               - Promote `primaryCursor = secondaryCursor`.
               - Pick next `framesUntilNextJump` in [minSegmentFrames, maxSegmentFrames].
       - Else:
           * Pull directly from `primaryCursor` into `outBuf` up to `framesUntilNextJump`.
           * Wrap safely if approaching `loopRegionEndFrame`.
*/

} // namespace nsl
