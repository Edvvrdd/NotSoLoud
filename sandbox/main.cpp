#include <cmath>
#include "raylib.h"

// TODO (NotSoLoud Step 1 — Include):
//   Once `nsl_sandbox` links `notsoloud` in CMake, include ONLY the public facade:
//   #include "notsoloud/AudioEngine.h"

int main()
{
    constexpr int kWinSize = 600;
    constexpr float kFloorY = 520.0f;
    constexpr float kBallRadius = 20.0f;
    constexpr float kMoveSpeed = 280.0f;
    constexpr float kJumpVel = -620.0f;
    constexpr float kGravity = 1500.0f;

    const Rectangle platform = { 210.0f, 420.0f, 180.0f, 20.0f };
    const Vector2 coinPositions[] = {
        { 300.0f, 380.0f },
        { 120.0f, 430.0f },
        { 480.0f, 430.0f },
        { 300.0f, 310.0f },
    };
    constexpr int kCoinCount = sizeof(coinPositions) / sizeof(coinPositions[0]);
    constexpr float kCoinRadius = 12.0f;

    // TODO (NotSoLoud Step 2 — Init & Load Sound Files):
    //   nsl::AudioEngine audio;
    //   audio.Init();
    //   nsl::SoundHandle jumpSound = audio.LoadSound("assets/jump.ogg");
    //   nsl::SoundHandle coinSound = audio.LoadSound("assets/coin.ogg");

    InitWindow(kWinSize, kWinSize, "NotSoLoud Sandbox");
    SetTargetFPS(60);

    Vector2 ball = { 300.0f, kFloorY - kBallRadius };
    Vector2 vel = { 0.0f, 0.0f };
    bool grounded = true;
    int coinIndex = 0;

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();
        if (dt > 0.05f) dt = 0.05f;

        // TODO (NotSoLoud Step 3 — Per-Frame Engine Update):
        //   audio.Update(dt);

        vel.x = 0.0f;
        if (IsKeyDown(KEY_A)) vel.x -= kMoveSpeed;
        if (IsKeyDown(KEY_D)) vel.x += kMoveSpeed;

        if (grounded && IsKeyPressed(KEY_SPACE))
        {
            vel.y = kJumpVel;
            grounded = false;

            // TODO (NotSoLoud Step 4 — Trigger Jump Sound):
            //   audio.PlaySound(jumpSound);
        }

        vel.y += kGravity * dt;
        ball.x += vel.x * dt;
        ball.y += vel.y * dt;

        // Keep inside window
        if (ball.x < kBallRadius) ball.x = kBallRadius;
        if (ball.x > kWinSize - kBallRadius) ball.x = kWinSize - kBallRadius;

        grounded = false;

        // Solid circle-vs-AABB platform collision
        float closestX = ball.x < platform.x ? platform.x : (ball.x > platform.x + platform.width ? platform.x + platform.width : ball.x);
        float closestY = ball.y < platform.y ? platform.y : (ball.y > platform.y + platform.height ? platform.y + platform.height : ball.y);
        float cdx = ball.x - closestX;
        float cdy = ball.y - closestY;
        float distSq = cdx * cdx + cdy * cdy;
        if (distSq < kBallRadius * kBallRadius)
        {
            float overlapX = (platform.width * 0.5f + kBallRadius) - std::fabs(ball.x - (platform.x + platform.width * 0.5f));
            float overlapY = (platform.height * 0.5f + kBallRadius) - std::fabs(ball.y - (platform.y + platform.height * 0.5f));
            if (overlapY <= overlapX)
            {
                if (ball.y < platform.y + platform.height * 0.5f)
                {
                    ball.y = platform.y - kBallRadius;
                    if (vel.y > 0.0f) vel.y = 0.0f;
                    grounded = true;
                }
                else
                {
                    ball.y = platform.y + platform.height + kBallRadius;
                    if (vel.y < 0.0f) vel.y = 0.0f;
                }
            }
            else
            {
                if (ball.x < platform.x + platform.width * 0.5f)
                    ball.x = platform.x - kBallRadius;
                else
                    ball.x = platform.x + platform.width + kBallRadius;
            }
        }

        // Floor landing
        if (ball.y + kBallRadius >= kFloorY)
        {
            ball.y = kFloorY - kBallRadius;
            vel.y = 0.0f;
            grounded = true;
        }

        // Coin pickup -> spawn next set position
        Vector2 coin = coinPositions[coinIndex];
        float dx = ball.x - coin.x;
        float dy = ball.y - coin.y;
        float hitDist = kBallRadius + kCoinRadius;
        if (dx * dx + dy * dy <= hitDist * hitDist)
        {
            // TODO (NotSoLoud Step 4 — Trigger Coin Sound):
            //   audio.PlaySound(coinSound);

            coinIndex = (coinIndex + 1) % kCoinCount;
        }

        BeginDrawing();
        ClearBackground(RAYWHITE);

        // Floor & platform
        DrawRectangle(0, (int)kFloorY, kWinSize, kWinSize - (int)kFloorY, DARKGRAY);
        DrawRectangleRec(platform, GRAY);

        // Coin & red ball
        coin = coinPositions[coinIndex];
        DrawCircleV(coin, kCoinRadius, GOLD);
        DrawCircleV(ball, kBallRadius, RED);

        EndDrawing();
    }

    CloseWindow();

    // TODO (NotSoLoud Step 5 — Shutdown):
    //   audio.Shutdown();

    return 0;
}
