#pragma once

// ============================================================================
// NotSoLoud — Bus-Level Spectral Ring-Mod & STFT Sidechain Compressor
//             (src/dsp/SpectralRingModCompressor.h)
// ============================================================================
// PURPOSE:
// - Optional, user-assignable bus DSP that carves frequency-specific headroom
//   for a sidechain driver (e.g., dialogue / footsteps carving space out of
//   music / ambience) and supports creative spectral ring-modulation effects.
// - When multiple target buses share the same sidechain driver, compute the
//   mono driver forward FFT ONCE per hop and reuse its magnitude spectrum.
//
// LATENCY, WINDOWING & REAL-TIME SAFETY NOTES:
// - FFT Size:      512 samples (power-of-two, ~10.67 ms at 48 kHz)
// - Hop Size:      128 samples (75% overlap, 4x overlap-add) or 256 (50% overlap)
// - Window:        Hann (or sqrt-Hann analysis + synthesis) for COLA
//                  (Constant Overlap-Add) unity reconstruction without clicks.
// - Latency:       Exactly 1 FFT frame (512 samples ≈ 10.67 ms @ 48 kHz).
//                  * Never place on ultra-low-latency SFX unless latency is acceptable
//                    or compensated on parallel dry buses.
//                  * Bypass path should crossfade cleanly when disabled.
// - RT Safety:     ALL ring buffers, Hann window LUT, FFT twiddle tables,
//                  complex spectrum buffers, and per-bin envelope followers MUST
//                  be pre-allocated in Init()—ZERO allocations in ProcessBlock().
// ============================================================================

namespace nsl {

// ----------------------------------------------------------------------------
// Configuration & Pre-Allocated STFT Buffers
// ----------------------------------------------------------------------------
/*
struct SpectralCompressorParams:
    - float thresholdDb;          // Sidechain magnitude threshold per bin
    - float ratio;                // Compression ratio (e.g., 4:1)
    - float attackMs;             // Per-bin envelope attack time
    - float releaseMs;            // Per-bin envelope release time
    - float ringModMix;           // [0.0 = pure spectral ducking .. 1.0 = spectral ring-mod]
    - float wetDryMix;            // Parallel wet/dry blend (compensate dry by 512 samples if used)

struct SpectralRingModCompressorState:
    // Compile-time / Init-time constants:
    //   static constexpr uint32_t kFftSize = 512;
    //   static constexpr uint32_t kHopSize = 128;   // 75% overlap (Hann COLA)
    //   static constexpr uint32_t kNumBins = kFftSize / 2 + 1; // 257 real-FFT bins

    // Pre-allocated buffers (NO heap allocs on audio thread):
    - float windowLut[kFftSize];                 // Precomputed sqrt-Hann window
    - float inputRingL[kFftSize], inputRingR[kFftSize];
    - float outputAccumL[kFftSize], outputAccumR[kFftSize];
    - float fftComplexWorkL[kFftSize * 2];       // Interleaved Re/Im
    - float fftComplexWorkR[kFftSize * 2];
    - float sharedDriverMag[kNumBins];           // Shared mono sidechain |FFT| (computed once)
    - float binEnvelope[kNumBins];               // Smoothed per-bin gain reduction state
    - uint32_t hopCounter;                       // Samples accumulated toward next kHopSize
*/

// ----------------------------------------------------------------------------
// STFT Overlap-Add Processing Pseudocode (AUDIO THREAD)
// ----------------------------------------------------------------------------
/*
// Called ONCE per hop for each active sidechain driver bus:
void AnalyzeSharedDriver(const float* monoDriverFrame, float* outDriverMag):
    1. Multiply `monoDriverFrame[0..kFftSize)` by `windowLut`.
    2. Run 512-pt real forward FFT (pre-allocated scratch, e.g. SoLoud FFT / KissFFT).
    3. Compute magnitude per bin: `outDriverMag[k] = sqrt(re*re + im*im)` for k in [0..kNumBins).

// Called per target bus inside `AudioThread::DataCallback`:
void ProcessBusBlock(float* stereoBusInOut,
                     const float* sharedDriverMag,
                     uint32_t frameCount,
                     const SpectralCompressorParams& params,
                     SpectralRingModCompressorState& state):
    For each sample frame i in [0 .. frameCount):
        1. Push `stereoBusInOut[i]` into `inputRingL / inputRingR`.
        2. Read synthesized output from `outputAccumL / outputAccumR` (shifted by hop)
           and write back to `stereoBusInOut[i]`.
        3. Increment `hopCounter`. When `hopCounter == kHopSize`:
           - Reset `hopCounter = 0`.
           - Window `inputRingL/R` with `windowLut` -> forward 512-pt FFT.
           - For each frequency bin k in [0 .. kNumBins):
               * Compare `sharedDriverMag[k]` against `params.thresholdDb`.
               * Smooth per-bin gain reduction using `attackMs` / `releaseMs`
                 into `state.binEnvelope[k]`.
               * Compute spectral ducking gain `duckGain = state.binEnvelope[k]`.
               * Optional spectral ring-mod hook: modulate bin complex value by
                 driver magnitude/carrier blended via `params.ringModMix`.
               * Apply `duckGain` to both L and R complex bins (preserves stereo image).
           - Inverse 512-pt FFT -> multiply by synthesis `windowLut` (normalized for
             75% COLA overlap) -> overlap-add into `outputAccumL / outputAccumR`.
*/

} // namespace nsl
