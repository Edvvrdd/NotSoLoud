#include <cmath>
#include "raylib.h"
#include "raymath.h"

// TODO (NotSoLoud Step 1 — Include):
//   #include "notsoloud/AudioEngine.h"

namespace {

constexpr int kWinW = 1280;
constexpr int kWinH = 720;

constexpr int kMapW = 15;
constexpr int kMapH = 15;
constexpr float kCellSize = 4.0f;
constexpr float kWallHeight = 3.5f;
constexpr float kEyeHeight = 1.7f;
constexpr float kPlayerRadius = 0.45f;
constexpr float kMoveSpeed = 5.0f;
constexpr float kMouseSensitivity = 0.0022f;

// Vertical view clamped to ~90 degrees total (±45 deg pitch) instead of 180 deg.
constexpr float kMaxPitchRad = 45.0f * DEG2RAD;

// '#' = solid wall, '.' = open floor, 'S' = player spawn, 'E' = spatial audio beacon
// Layout mixes narrow corridors, turns, and open rooms/doorways for occlusion & portal testing.
const char* kMazeMap[kMapH] = {
    "###############",
    "#S..#.....#..E#",
    "#.#.#.###.#.#.#",
    "#.#...#...#.#.#",
    "#.#####.###.#.#",
    "#.....#.....#.#",
    "###.#.#####.#.#",
    "#E..#...#...#.#",
    "#.#####.#.###.#",
    "#.#.....#.....#",
    "#.#.#########.#",
    "#.#...#...#...#",
    "#.###.#.#.#.###",
    "#.....#.#....E#",
    "###############",
};

bool IsWallCell(int gx, int gz)
{
    if (gx < 0 || gx >= kMapW || gz < 0 || gz >= kMapH) return true;
    return kMazeMap[gz][gx] == '#';
}

// Push a 2D circle (player on XZ plane) out of any overlapping solid grid cell.
void ResolveMazeCollision(Vector3& pos)
{
    int minX = (int)std::floor((pos.x - kPlayerRadius) / kCellSize);
    int maxX = (int)std::floor((pos.x + kPlayerRadius) / kCellSize);
    int minZ = (int)std::floor((pos.z - kPlayerRadius) / kCellSize);
    int maxZ = (int)std::floor((pos.z + kPlayerRadius) / kCellSize);

    for (int gz = minZ; gz <= maxZ; ++gz)
    {
        for (int gx = minX; gx <= maxX; ++gx)
        {
            if (!IsWallCell(gx, gz)) continue;

            float boxMinX = gx * kCellSize;
            float boxMaxX = boxMinX + kCellSize;
            float boxMinZ = gz * kCellSize;
            float boxMaxZ = boxMinZ + kCellSize;

            float closestX = Clamp(pos.x, boxMinX, boxMaxX);
            float closestZ = Clamp(pos.z, boxMinZ, boxMaxZ);

            float dx = pos.x - closestX;
            float dz = pos.z - closestZ;
            float distSq = dx * dx + dz * dz;

            if (distSq < kPlayerRadius * kPlayerRadius)
            {
                if (distSq > 1e-6f)
                {
                    float dist = std::sqrt(distSq);
                    float push = kPlayerRadius - dist;
                    pos.x += (dx / dist) * push;
                    pos.z += (dz / dist) * push;
                }
                else
                {
                    pos.x += kPlayerRadius;
                }
            }
        }
    }
}

} // namespace

int main()
{
    // Scan map for player spawn and spatial audio beacon positions
    Vector3 playerPos = { kCellSize * 1.5f, kEyeHeight, kCellSize * 1.5f };
    Vector3 beacons[8] = {};
    int beaconCount = 0;

    for (int gz = 0; gz < kMapH; ++gz)
    {
        for (int gx = 0; gx < kMapW; ++gx)
        {
            char c = kMazeMap[gz][gx];
            float wx = (gx + 0.5f) * kCellSize;
            float wz = (gz + 0.5f) * kCellSize;
            if (c == 'S')
            {
                playerPos = { wx, kEyeHeight, wz };
            }
            else if (c == 'E' && beaconCount < 8)
            {
                beacons[beaconCount++] = { wx, 1.4f, wz };
            }
        }
    }

    // TODO (NotSoLoud Step 2 — Init Engine & Create Spatial Emitters):
    //   nsl::AudioEngine audio;
    //   audio.Init();
    //   nsl::SoundHandle beaconLoop = audio.LoadSound("assets/beacon.ogg");
    //   for (int i = 0; i < beaconCount; ++i) {
    //       nsl::EmitterParams params{};
    //       // set params.position = beacons[i], spatialize = true, simulatedDb, etc.
    //       audio.CreateEmitter(params);
    //   }

    InitWindow(kWinW, kWinH, "NotSoLoud 3D Maze Sandbox");
    SetTargetFPS(60);
    DisableCursor();

    float yaw = 0.0f;   // Radians around +Y (0 faces +X)
    float pitch = 0.0f; // Radians, clamped to [-45 deg, +45 deg] (~90 deg vertical cone)

    Camera3D camera = {};
    camera.position = playerPos;
    camera.up = { 0.0f, 1.0f, 0.0f };
    camera.fovy = 70.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();
        if (dt > 0.05f) dt = 0.05f;

        // Mouse look with clamped ~90-degree vertical view
        Vector2 mouseDelta = GetMouseDelta();
        yaw += mouseDelta.x * kMouseSensitivity;
        pitch = Clamp(pitch - mouseDelta.y * kMouseSensitivity, -kMaxPitchRad, kMaxPitchRad);

        Vector3 forward = {
            std::cos(pitch) * std::cos(yaw),
            std::sin(pitch),
            std::cos(pitch) * std::sin(yaw)
        };

        // Horizontal movement vectors on XZ plane (no flying, no jumping)
        Vector3 flatForward = { std::cos(yaw), 0.0f, std::sin(yaw) };
        Vector3 flatRight = { -std::sin(yaw), 0.0f, std::cos(yaw) };

        Vector3 move = { 0.0f, 0.0f, 0.0f };
        if (IsKeyDown(KEY_W)) move = Vector3Add(move, flatForward);
        if (IsKeyDown(KEY_S)) move = Vector3Subtract(move, flatForward);
        if (IsKeyDown(KEY_D)) move = Vector3Add(move, flatRight);
        if (IsKeyDown(KEY_A)) move = Vector3Subtract(move, flatRight);

        if (Vector3LengthSqr(move) > 0.0f)
        {
            move = Vector3Scale(Vector3Normalize(move), kMoveSpeed * dt);
            playerPos.x += move.x;
            playerPos.z += move.z;
            ResolveMazeCollision(playerPos);
        }

        playerPos.y = kEyeHeight;
        camera.position = playerPos;
        camera.target = Vector3Add(playerPos, forward);

        // TODO (NotSoLoud Step 3 — Update Listener & Engine):
        //   nsl::ListenerState listener{};
        //   // listener.position = playerPos, listener.forward = forward, listener.up = {0,1,0}
        //   audio.SetListener(listener);
        //   audio.Update(dt);

        BeginDrawing();
        ClearBackground(Color{ 24, 28, 36, 255 });

        BeginMode3D(camera);

        // Floor & ceiling planes
        float mapWorldW = kMapW * kCellSize;
        float mapWorldH = kMapH * kCellSize;
        DrawPlane({ mapWorldW * 0.5f, 0.0f, mapWorldH * 0.5f }, { mapWorldW, mapWorldH }, Color{ 62, 66, 74, 255 });
        DrawCube({ mapWorldW * 0.5f, kWallHeight + 0.05f, mapWorldH * 0.5f }, mapWorldW, 0.1f, mapWorldH, Color{ 38, 42, 50, 255 });

        // Maze walls
        for (int gz = 0; gz < kMapH; ++gz)
        {
            for (int gx = 0; gx < kMapW; ++gx)
            {
                if (!IsWallCell(gx, gz)) continue;

                Vector3 center = {
                    (gx + 0.5f) * kCellSize,
                    kWallHeight * 0.5f,
                    (gz + 0.5f) * kCellSize
                };
                Color wallCol = ((gx + gz) & 1) ? Color{ 118, 126, 140, 255 } : Color{ 104, 112, 126, 255 };
                DrawCube(center, kCellSize, kWallHeight, kCellSize, wallCol);
                DrawCubeWires(center, kCellSize, kWallHeight, kCellSize, Color{ 50, 54, 62, 255 });
            }
        }

        // Spatial audio emitter beacons (visual markers for testing HRTF / occlusion later)
        for (int i = 0; i < beaconCount; ++i)
        {
            DrawSphere(beacons[i], 0.35f, GOLD);
            DrawSphereWires(beacons[i], 0.42f, 8, 8, ORANGE);
        }

        EndMode3D();

        // Simple center crosshair
        DrawLine(kWinW / 2 - 6, kWinH / 2, kWinW / 2 + 6, kWinH / 2, RAYWHITE);
        DrawLine(kWinW / 2, kWinH / 2 - 6, kWinW / 2, kWinH / 2 + 6, RAYWHITE);

        // Minimal debug HUD for spatial audio testing
        DrawText("WASD: Walk | Mouse: Look (pitch clamped +/-45 deg) | ESC: Quit", 16, 16, 18, RAYWHITE);
        DrawText(TextFormat("Listener Pos: (%.2f, %.2f, %.2f)  Fwd: (%.2f, %.2f, %.2f)  Beacons: %d",
            playerPos.x, playerPos.y, playerPos.z, forward.x, forward.y, forward.z, beaconCount),
            16, 42, 16, LIGHTGRAY);

        EndDrawing();
    }

    EnableCursor();
    CloseWindow();

    // TODO (NotSoLoud Step 4 — Shutdown):
    //   audio.Shutdown();

    return 0;
}
