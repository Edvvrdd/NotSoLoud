// ============================================================================
// NotSoLoud — Spatialization & Acoustic Propagation (src/SpatialSystem.cpp)
// ============================================================================
// ARCHITECTURE:
// - Wraps CPU-only Steam Audio (`IPLContext`, `IPLHRTF`, binaural effects)
//   plus NotSoLoud's room-and-portal graph (fed by voxel-to-portal baking).
// - Heavy graph search (A* pathing, portal visibility) runs on the GAME THREAD
//   during AudioEngine::Update() and publishes lightweight acoustic snapshots.
// - `ProcessSpatialVoice(...)` runs on the AUDIO THREAD and MUST be RT-safe
//   (uses pre-allocated per-voice IPLBinauralEffect / IPLAudioBuffer scratch).
// ============================================================================

namespace nsl {

// ----------------------------------------------------------------------------
// Steam Audio Lifecycle & Room-and-Portal Graph Data Structure
// ----------------------------------------------------------------------------
/*
struct RoomNode:
    - uint32_t roomId;
    - float    rt60;              // Reverb decay time / room absorption preset
    - float    volume;            // Approximate room volume for early reflections
    - uint32_t firstPortalIdx;    // Slice into flat portal adjacency array (cache-friendly)
    - uint32_t portalCount;

struct PortalEdge:
    - uint32_t targetRoomId;
    - float    center[3];         // World-space portal aperture center
    - float    normal[3];         // Portal plane normal
    - float    width, height;     // Opening dimensions (drives diffraction & occlusion)
    - float    openness;          // [0.0 = closed door, 1.0 = fully open]

struct PortalGraph:
    - Flat pre-allocated arrays of RoomNode and PortalEdge (built/loaded on game thread).
    - Game thread runs A* from emitter room -> listener room to find shortest
      acoustic path length, effective portal aperture direction, and diffraction loss.

struct SpatialSystemState:
    // Steam Audio C API handles (CPU-only, created on game thread in Init()):
    - IPLContext       iplContext;      // iplContextCreate(...)
    - IPLAudioSettings audioSettings;   // samplingRate (48000), frameSize (512)
    - IPLHRTF          iplHrtf;         // iplHRTFCreate(...) default SOFA HRTF

    // Pre-allocated pool of per-voice Steam Audio DSP objects (NO RT allocations):
    - IPLBinauralEffect   binauralEffects[MAX_SPATIAL_VOICES];
    - IPLAudioBuffer      monoInBuffer;    // points to pre-allocated scratch
    - IPLAudioBuffer      stereoOutBuffer; // points to pre-allocated scratch

    // Per-voice unified EQ state (src/dsp/UnifiedAttenuationEQ.h):
    - UnifiedAttenuationEQ voiceEQs[MAX_SPATIAL_VOICES];

    // Room-and-portal graph (queried on game thread; immutable snapshot during RT):
    - PortalGraph portalGraph;
*/

// ----------------------------------------------------------------------------
// Lifecycle Pseudocode (Game Thread ONLY)
// ----------------------------------------------------------------------------
/*
bool SpatialSystem::Init(sampleRate, frameSize):
    1. Create IPLContext (CPU-only, default allocator/SIMD level).
    2. Set IPLAudioSettings { sampleRate, frameSize }.
    3. Create IPLHRTF (default HRTF, volume = 1.0f).
    4. Pre-allocate pool of IPLBinauralEffect instances (one per spatial voice slot)
       and pre-allocated deinterleaved IPLAudioBuffer scratch arrays.
    5. Reset per-voice UnifiedAttenuationEQ filter states.

void SpatialSystem::Shutdown():
    1. Release all pooled IPLBinauralEffect instances.
    2. Release IPLHRTF and IPLContext.
    3. Free pre-allocated scratch buffers.
*/

// ----------------------------------------------------------------------------
// ProcessSpatialVoice(...) Pseudocode (AUDIO THREAD — REAL-TIME SAFE)
// ----------------------------------------------------------------------------
/*
void SpatialSystem::ProcessSpatialVoice(const float* monoIn,
                                        float* stereoOut,
                                        float* reverbSendOut,
                                        uint32_t frameCount,
                                        uint32_t voiceSlot,
                                        const EmitterParams& emitter,
                                        const ListenerState& listener,
                                        const AcousticSnapshot& acoustics):
    // STEP 1: Map Decoupled `simulatedDb` Through a Perceptual Curve
    //   - `emitter.simulatedDb` is independent of `emitter.playbackGain`.
    //   - Compute perceptual energy factor:
    //       perceivedEnergy = PerceptualDbCurve(emitter.simulatedDb)
    //   - Use `perceivedEnergy` + `acoustics.occlusion` to determine:
    //       * Occlusion bleed (a 120 dB explosion bleeds low-mids through a wall
    //         differently than a 40 dB whisper, even if both play at the same dry gain).
    //       * Reverb send level (accumulated into `reverbSendOut` scaled by room RT60
    //         and `perceivedEnergy`, decoupled from dry `playbackGain`).

    // STEP 2: Apply Unified Distance + Humidity + Occlusion 3-Band EQ
    //   - Compute combined 3-band EQ targets (Low / Mid / High gains) from:
    //       * Geometric distance attenuation (using dual-origin `attenuationOrigin` if set)
    //       * Atmospheric / humidity high-frequency air absorption
    //       * Wall / portal occlusion + `simulatedDb` bleed compensation
    //   - Smooth EQ coefficients per-block/per-sample to prevent zipper noise.
    //   - Process `monoIn` in-place through `voiceEQs[voiceSlot]`.

    // STEP 3: Apply Binaural Spatialization / Portal Diffraction
    //   - Compute relative direction vector from listener to effective sound origin
    //     (direct emitter position if line-of-sight, or virtual portal aperture
    //     position from the A* room-and-portal graph if diffracted).
    //   - Apply `iplBinauralEffectApply(...)` on `binauralEffects[voiceSlot]` using
    //     `iplHrtf` and pre-allocated `IPLAudioBuffer` scratch (zero allocations).
    //   - Scale binauralized dry output by `emitter.playbackGain` * distanceGain
    //     and write interleaved stereo samples to `stereoOut`.
*/

} // namespace nsl
