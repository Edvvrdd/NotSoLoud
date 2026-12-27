// ============================================================================
// NotSoLoud — Real-Time Audio Thread & miniaudio Backend (src/AudioThread.cpp)
// ============================================================================
// HARD REAL-TIME SAFETY RULES INSIDE `data_callback`:
//   - NO heap allocations (new / delete / malloc / std::vector::push_back)
//   - NO mutexes, locks, condition variables, or blocking OS calls
//   - NO file I/O, logging, or exception throwing
//   - ALL scratch buffers (voice, spatial, MIDI, master, FFT) MUST be
//     pre-allocated during AudioThread::Init() before the device starts.
// ============================================================================

namespace nsl {

// ----------------------------------------------------------------------------
// Pre-Allocated Scratch Buffers & Device State (Owned by AudioThread)
// ----------------------------------------------------------------------------
/*
struct AudioThreadState:
    - ma_device          device;          // miniaudio playback device
    - uint32_t           sampleRate;      // e.g., 48000 Hz
    - uint32_t           channels;        // e.g., 2 (stereo output)
    - uint32_t           maxBlockFrames;  // e.g., 512 frames (matches Steam Audio & STFT)

    // Pre-allocated, cache-aligned float buffers (sized at Init, never resized in RT):
    - float* voiceScratchBuf;             // [maxBlockFrames * 2] single voice PCM pull
    - float* spatialOutBuf;               // [maxBlockFrames * 2] binauralized voice output
    - float* midiBusBuf;                  // [maxBlockFrames * 2] MidiMusicSystem bus output
    - float* masterBusBuf;                // [maxBlockFrames * 2] summed master mix
    - float* sidechainDriverBuf;          // [maxBlockFrames]     mono driver for spectral sidechain

    // Non-owning pointers to subsystems & lock-free queues (outlive AudioThread):
    - LockFreeCommandQueue* cmdQueue;
    - LockFreeFeedbackQueue* feedbackQueue;
    - SpatialSystem*        spatialSystem;
    - MidiMusicSystem*      midiMusicSystem;
    - SpectralRingModCompressor* masterCompressor; // optional bus DSP
*/

// ----------------------------------------------------------------------------
// miniaudio Device Initialization Pseudocode (Game Thread)
// ----------------------------------------------------------------------------
/*
bool AudioThread::Init(sampleRate, blockFrames, ...):
    1. Allocate all pre-allocated scratch buffers sized for `maxBlockFrames`.
    2. Configure `ma_device_config`:
       - deviceType          = ma_device_type_playback
       - playback.format     = ma_format_f32
       - playback.channels   = 2
       - sampleRate          = sampleRate (e.g., 48000)
       - periodSizeInFrames  = blockFrames (e.g., 512)
       - dataCallback        = &AudioThread::DataCallback
       - pUserData           = this
    3. Call ma_device_init(nullptr, &config, &device).
    4. Call ma_device_start(&device) — RT audio thread is now live.
*/

// ----------------------------------------------------------------------------
// Real-Time Audio Callback Pseudocode (AUDIO THREAD ONLY)
// ----------------------------------------------------------------------------
/*
static void AudioThread::DataCallback(ma_device* pDevice,
                                      void* pOutput,
                                      const void* pInput,
                                      ma_uint32 frameCount):
    (void)pInput;
    auto* self = static_cast<AudioThread*>(pDevice->pUserData);
    float* out = static_cast<float*>(pOutput);

    // Note: If frameCount > maxBlockFrames, slice into fixed chunks <= maxBlockFrames
    // so all pre-allocated scratch buffers and Steam Audio / STFT frame sizes stay exact.

    // STEP 1: Drain Lock-Free Command Queue
    //   - Pop all pending POD commands from `cmdQueue` (wait-free / lock-free).
    //   - Apply PlayVoice, StopVoice, SetListener, SetEmitter, and MidiControl
    //     directly to audio-thread-owned voice slots & parameter smoothers.
    //   - ZERO allocations, ZERO mutexes, ZERO file I/O.

    // STEP 2: Clear Pre-Allocated Bus Buffers & Pull PCM Blocks
    //   - Zero `masterBusBuf` and `midiBusBuf`.
    //   - For each active voice (stripped SoLoud core Wav / WavStream / Sfxr / Speech):
    //       * Pull `chunkFrames` of PCM into `voiceScratchBuf`.
    //       * (If texture voice uses RandomLoopPoint, advance randomized loop window.)
    //       * If voice finished: mark slot inactive and push VoiceFinished event to
    //         `feedbackQueue` (game thread handles cleanup).
    //   - Pull MIDI music block into `midiBusBuf`:
    //       * `midiMusicSystem->RenderMidiBlock(midiBusBuf, chunkFrames, sampleRate)`

    // STEP 3: Route Spatialized Voices Through SpatialSystem
    //   - For each active voice:
    //       * If voice.spatialize:
    //           - `spatialSystem->ProcessSpatialVoice(voiceScratchBuf, spatialOutBuf,
    //                                                 chunkFrames, voice.emitterParams,
    //                                                 listenerState)`
    //           - Accumulate `spatialOutBuf` into `masterBusBuf` (and reverb send bus).
    //       * Else (2D / UI / non-spatial):
    //           - Apply dry gain and accumulate `voiceScratchBuf` into `masterBusBuf`.

    // STEP 4: Sum to Master Bus & Run Custom DSP Chain
    //   - Sum `midiBusBuf` (treated as a standard bus) into `masterBusBuf`.
    //   - Sum shared reverb / auxiliary buses into `masterBusBuf`.
    //   - Run bus-level custom DSP placeholder:
    //       * `SpectralRingModCompressor` (RingMod + 512-pt STFT sidechain compressor)
    //         on assigned bus(es) using pre-allocated FFT/overlap-add buffers.
    //       * Safety waveshaper / soft-clipper on master bus.

    // STEP 5: Write Final Clamped Buffer to `pOutput`
    //   - Hard-clamp / sanitize NaNs and infinities to [-1.0f, 1.0f].
    //   - Copy interleaved stereo float samples from `masterBusBuf` to `out`.
*/

} // namespace nsl
