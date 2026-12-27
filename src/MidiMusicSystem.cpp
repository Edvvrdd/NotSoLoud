// ============================================================================
// NotSoLoud — MIDI Music Prototyping System (src/MidiMusicSystem.cpp)
// ============================================================================
// PURPOSE:
// - Enables rapid MIDI-first music prototyping using TinySoundFont (`tsf.h`)
//   and TinyMidiLoader (`tml.h`) before final `.ogg` stems are delivered.
// - Treated as a STANDARD AUDIO BUS summed inside `AudioThread::DataCallback`,
//   so MIDI music automatically shares master volume, sidechain compression,
//   and mixing infrastructure with `.ogg` music stems.
//
// THREADING BOUNDARY:
// - SoundFont (`.sf2`) loading and MIDI (`.mid`) parsing happen on the GAME
//   THREAD (file I/O + heap allocations are forbidden on the audio thread).
// - `RenderMidiBlock(...)` runs on the AUDIO THREAD and MUST be RT-safe.
// ============================================================================

namespace nsl {

// ----------------------------------------------------------------------------
// TinySoundFont & TinyMidiLoader State (Owned by MidiMusicSystem)
// ----------------------------------------------------------------------------
/*
struct MidiMusicState:
    // Vendor handles (hidden inside .cpp; never exposed in public headers):
    - tsf*         soundFont;       // Loaded via tsf_load_filename() on game thread
    - tml_message* midiHead;        // Linked list of parsed MIDI events (tml_load_filename)
    - tml_message* midiCursor;      // Current playback event pointer (audio thread)

    // Playback state (mutated on audio thread via lock-free commands):
    - double       playbackTimeMs;  // Current song position in milliseconds
    - float        busGain;         // Linear bus volume (smoothed to avoid clicks)
    - bool         isPlaying;
    - bool         isLooping;

    // Lifecycle note:
    // - Swapping to a new .mid or .sf2 pushes the old pointer to the RT -> Game
    //   Thread feedback queue so the game thread calls tml_free() / tsf_close().
*/

// ----------------------------------------------------------------------------
// Game-Thread Setup Pseudocode (NON-Real-Time)
// ----------------------------------------------------------------------------
/*
bool MidiMusicSystem::LoadSoundFont(const char* sf2Path, uint32_t sampleRate):
    1. Load SoundFont via `tsf_load_filename(sf2Path)` on game thread.
    2. Configure output format:
       `tsf_set_output(sf, TSF_STEREO_INTERLEAVED, sampleRate, 0.0f)`.
    3. Optionally cap max voices (`tsf_set_max_voices(sf, 64)`) for deterministic CPU.
    4. Hand `sf` pointer to AudioThread via lock-free command (retire old `tsf*`
       back to game thread for `tsf_close`).

bool MidiMusicSystem::LoadMidi(const char* midiPath):
    1. Parse `.mid` file via `tml_load_filename(midiPath)` on game thread.
    2. Hand immutable `tml_message*` list to AudioThread via lock-free command
       (retire previous `tml_message*` back to game thread for `tml_free`).
*/

// ----------------------------------------------------------------------------
// RenderMidiBlock(...) Pseudocode (AUDIO THREAD — REAL-TIME SAFE)
// ----------------------------------------------------------------------------
/*
void MidiMusicSystem::RenderMidiBlock(float* outStereoInterleaved,
                                      uint32_t frameCount,
                                      uint32_t sampleRate):
    // Early-out if !isPlaying || !soundFont || !midiHead:
    //   (Caller already zeroed `midiBusBuf`; nothing to render.)

    // STEP 1: Sub-Block Event Scheduling Loop (sample-accurate or 64-frame slices)
    //   - Slice `frameCount` into small sub-blocks (e.g., 64 frames) so MIDI events
    //     (Note On/Off, Program Change, Pitch Bend, CC) land with tight timing:
    //       while framesRemaining > 0:
    //         stepFrames = min(framesRemaining, 64)
    //         playbackTimeMs += (stepFrames * 1000.0) / sampleRate
    //
    //         // Advance `midiCursor` while `midiCursor->time <= playbackTimeMs`:
    //         //   - TML_PROGRAM_CHANGE -> tsf_channel_set_presetnumber(...)
    //         //   - TML_NOTE_ON        -> tsf_channel_note_on(...)
    //         //   - TML_NOTE_OFF       -> tsf_channel_note_off(...)
    //         //   - TML_PITCH_BEND     -> tsf_channel_set_pitchwheel(...)
    //         //   - TML_CONTROL_CHANGE -> tsf_channel_midi_control(...)
    //         //   - Advance midiCursor = midiCursor->next
    //
    //         // Render synth audio directly into pre-allocated bus slice:
    //         //   tsf_render_float(soundFont, outPtr, stepFrames, 0)
    //         //   outPtr += stepFrames * 2
    //         //   framesRemaining -= stepFrames

    // STEP 2: Loop Handling
    //   - If `midiCursor == nullptr`:
    //       * If `isLooping`: reset `midiCursor = midiHead`, `playbackTimeMs = 0.0`,
    //         and send all-notes-off to avoid stuck notes across loop boundary.
    //       * Else: set `isPlaying = false` and let active synth tails decay naturally.

    // STEP 3: Bus Gain Scaling
    //   - Apply smoothed `busGain` to `outStereoInterleaved[0 .. frameCount * 2)`.
    //   - AudioThread then sums this buffer into `masterBusBuf` like any other bus.
*/

} // namespace nsl
