#pragma once

// ============================================================================
// NotSoLoud — Public Engine Facade (include/notsoloud/AudioEngine.h)
// ============================================================================
// STRICT ENCAPSULATION BOUNDARY:
// - This is the ONLY header game code (or the Raylib sandbox) should include.
// - ZERO headers from `vendor/` (miniaudio, SoLoud, Steam Audio, TinySoundFont)
//   may ever be included here. All vendor types live behind `AudioEngine::Impl`.
// ============================================================================

#include <cstdint>
#include <memory>

namespace nsl {

// ----------------------------------------------------------------------------
// Opaque Handles & Plain Data Types (Game Thread <-> Engine Boundary)
// ----------------------------------------------------------------------------
// All types below are POD / value types safe to copy across the game-thread
// boundary into lock-free SPSC command packets (no heap pointers or mutexes).

// TODO: SoundHandle — opaque handle (e.g., uint32_t / generational index)
//       representing a loaded sound asset or active voice instance.
struct SoundHandle {
    // uint32_t id = 0;
};

// TODO: EmitterID — opaque handle (e.g., uint32_t / generational index)
//       identifying a positioned 3D/2.5D sound emitter in the world.
struct EmitterID {
    // uint32_t id = 0;
};

// TODO: ListenerState — listener transform for spatialization.
//       Supports dual-origin / offset listener (e.g., 2.5D / isometric:
//       separate attenuation origin vs. orientation/camera origin).
struct ListenerState {
    // float position[3];          // World-space ear / camera position
    // float forward[3];           // Normalized forward vector
    // float up[3];                // Normalized up vector
    // float velocity[3];          // Optional Doppler velocity
    // float attenuationOrigin[3]; // Optional decoupled distance origin (2.5D)
};

// TODO: EmitterParams — per-emitter acoustic & playback parameters.
//       KEY DESIGN RULE: `simulatedDb` is intentionally DECOUPLED from
//       dry `playbackGain`.
//       - `simulatedDb` represents physical source loudness (SPL / energy)
//         used to drive occlusion bleed, portal propagation, and reverb send.
//       - `playbackGain` controls the final dry mix level independently so
//         quiet UI/gameplay mixes can still sound physically "loud in a room".
struct EmitterParams {
    // float position[3];
    // float velocity[3];
    // float playbackGain;   // Dry linear gain (decoupled from acoustics)
    // float simulatedDb;    // Physical source loudness in dB (drives occlusion & reverb send)
    // float minDistance;
    // float maxDistance;
    // bool  spatialize;
};

// ----------------------------------------------------------------------------
// AudioEngine — Public Facade (PIMPL)
// ----------------------------------------------------------------------------
class AudioEngine {
public:
    AudioEngine();
    ~AudioEngine();

    // Non-copyable (owns unique_ptr<Impl> and real-time audio device lifetime)
    AudioEngine(const AudioEngine&) = delete;
    AudioEngine& operator=(const AudioEngine&) = delete;

    // ------------------------------------------------------------------------
    // Lifecycle (Call from Main / Game Thread ONLY)
    // ------------------------------------------------------------------------
    // TODO: bool Init(/* AudioConfig */);
    //   1. Allocate `m_impl` (pre-allocates command queue, scratch buffers, voice pool).
    //   2. Initialize `SpatialSystem` (Steam Audio IPLContext + IPLHRTF) on game thread.
    //   3. Initialize `MidiMusicSystem` (TinySoundFont SoundFont bank if configured).
    //   4. Start `AudioThread` (miniaudio device + real-time data_callback).

    // TODO: void Shutdown();
    //   1. Stop and uninit `AudioThread` FIRST (guarantees callback is no longer running).
    //   2. Tear down `MidiMusicSystem` and `SpatialSystem`.
    //   3. Reset `m_impl`.

    // TODO: void Update(float dt);
    //   - Called once per game frame on the game thread (NON-real-time).
    //   - Runs non-RT work: hot-reload polling, room/portal A* graph queries,
    //     emitter culling/priority sorting, and flushes batched state snapshots
    //     into the lock-free command queue for the audio thread.

    // ------------------------------------------------------------------------
    // Sound Playback (Game Thread -> Enqueues Lock-Free Commands)
    // ------------------------------------------------------------------------
    // TODO: SoundHandle LoadSound(const char* path);
    //   - Decode/open `.ogg` asset off the audio thread (file I/O never on RT thread).
    //
    // TODO: SoundHandle PlaySound(SoundHandle asset, float gain = 1.0f);
    //   - Enqueue PlayVoice command into lock-free queue; returns voice handle.
    //
    // TODO: void StopSound(SoundHandle voice);
    //   - Enqueue StopVoice command (with short anti-click fade on audio thread).

    // ------------------------------------------------------------------------
    // Listener & Emitter Updates (Game Thread -> Lock-Free Queue)
    // ------------------------------------------------------------------------
    // TODO: void SetListener(const ListenerState& state);
    //   - Enqueue ListenerUpdate command for next audio callback block.
    //
    // TODO: EmitterID CreateEmitter(const EmitterParams& params);
    // TODO: void UpdateEmitter(EmitterID id, const EmitterParams& params);
    // TODO: void DestroyEmitter(EmitterID id);
    //   - Stage emitter changes on game thread; commit acoustic parameters
    //     (including decoupled `simulatedDb`) to audio thread via lock-free queue.

    // ------------------------------------------------------------------------
    // MIDI Music Control (MIDI-First Prototyping Workflow)
    // ------------------------------------------------------------------------
    // TODO: bool LoadSoundFont(const char* sf2Path);
    //   - Load .sf2 bank on game thread before starting MIDI playback.
    //
    // TODO: bool PlayMidi(const char* midiPath, bool loop = true);
    //   - Parse .mid via TinyMidiLoader on game thread, hand immutable event list
    //     to MidiMusicSystem via lock-free swap/command.
    //
    // TODO: void StopMidi();
    // TODO: void SetMidiVolume(float gain);

private:
    // PIMPL: hides all vendor headers, RT thread state, lock-free queues,
    // and pre-allocated DSP buffers from public consumers.
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace nsl
