#include <cstdio>

#include "soloud.h"
#include "soloud_sfxr.h"

#define CHECK(cond) do { if (!(cond)) { std::fprintf(stderr, "FAIL: %s (line %d)\n", #cond, __LINE__); return 1; } } while (0)

int main()
{
    // Verify AUTO selects MiniAudio as the primary backend and mixes audio cleanly
    SoLoud::Soloud soloud;
    SoLoud::result res = soloud.init();
    std::printf("AUTO init=%u backend_id=%u backend=%s sr=%u ch=%u buf=%u\n",
        res,
        soloud.getBackendId(),
        soloud.getBackendString() ? soloud.getBackendString() : "(null)",
        soloud.getBackendSamplerate(),
        soloud.getBackendChannels(),
        soloud.getBackendBufferSize());
    CHECK(res == SoLoud::SO_NO_ERROR);
    CHECK(soloud.getBackendId() == SoLoud::Soloud::MINIAUDIO);

    SoLoud::Sfxr sfx;
    sfx.loadPreset(SoLoud::Sfxr::COIN, 1);
    soloud.play(sfx);

    float buf[512 * 2] = {};
    soloud.mix(buf, 512);
    soloud.deinit();

    return 0;
}
