// ParticleArt: GPU particles with raylib and OpenGL 4.3 compute shaders.

#include "raylib.h"
#include "rlgl.h"
#include "Shaders.h"
#include <vector>
#include <cmath>

// Must match the Particle struct in the shaders (std430 layout).
struct GpuParticle {
    Vector2 pos;
    Vector2 vel;
    Vector4 color;  // 0..1
};
static_assert(sizeof(GpuParticle) == 32, "layout incompatible with shader");

constexpr int PARTICLE_COUNT = 1000000;
constexpr int TARGET_FPS = 1000;
constexpr float REFERENCE_FPS = 60.0f;        // speeds are tuned for 60 FPS
constexpr float MOUSE_INFLUENCE_RADIUS = 500.0f;
constexpr float VELOCITY_RANGE = 2.0f;

/** @brief Returns a random float between min and max. */
float RandomFloat(float min, float max) {
    float t = GetRandomValue(0, 10000) / 10000.0f;
    return min + t * (max - min);
}

/** @brief Creates particles with random positions, velocities and blue to violet colors. */
std::vector<GpuParticle> CreateParticles(Vector2 screen) {
    std::vector<GpuParticle> particles(PARTICLE_COUNT);
    for (GpuParticle& p : particles) {
        p.pos = { RandomFloat(0, screen.x), RandomFloat(0, screen.y) };
        p.vel = { RandomFloat(-VELOCITY_RANGE, VELOCITY_RANGE),
                  RandomFloat(-VELOCITY_RANGE, VELOCITY_RANGE) };
        p.color = ColorNormalize(ColorFromHSV(RandomFloat(180, 300), 0.8f, 1.0f));
    }
    return particles;
}

int main() {
    SetConfigFlags(FLAG_FULLSCREEN_MODE);
    InitWindow(0, 0, "Particles");
    SetTargetFPS(TARGET_FPS);

    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    const Vector2 screen = { (float)width, (float)height };

    // Particles live on the GPU: the CPU copy is freed right after the upload
    unsigned int ssbo = 0;
    {
        std::vector<GpuParticle> particles = CreateParticles(screen);
        ssbo = rlLoadShaderBuffer((unsigned int)(particles.size() * sizeof(GpuParticle)),
            particles.data(), RL_DYNAMIC_COPY);
    }

    // Physics shader
    unsigned int computeShader = rlCompileShader(COMPUTE_CODE, RL_COMPUTE_SHADER);
    unsigned int compute = rlLoadComputeShaderProgram(computeShader);
    const int mouseLoc = rlGetLocationUniform(compute, "uMouse");
    const int screenLoc = rlGetLocationUniform(compute, "uScreen");
    const int framesLoc = rlGetLocationUniform(compute, "uFrames");
    const int radiusLoc = rlGetLocationUniform(compute, "uRadius");
    const int strengthLoc = rlGetLocationUniform(compute, "uStrength");

    // Drawing shader
    Shader render = LoadShaderFromMemory(VERTEX_CODE, FRAGMENT_CODE);
    const int renderScreenLoc = GetShaderLocation(render, "uScreen");
    unsigned int vao = rlLoadVertexArray();  // empty: data comes from the SSBO

    // Texture that keeps the previous frames, for the trails
    RenderTexture2D trail = LoadRenderTexture(width, height);
    BeginTextureMode(trail);
    ClearBackground(BLACK);
    EndTextureMode();

    while (!WindowShouldClose()) {
        const Vector2 mouse = GetMousePosition();
        const float frames = GetFrameTime() * REFERENCE_FPS;
        float strength = 0.0f;
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))  strength += 1.0f;
        if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) strength -= 1.0f;

        // Update positions
        rlEnableShader(compute);
        rlSetUniform(mouseLoc, &mouse, RL_SHADER_UNIFORM_VEC2, 1);
        rlSetUniform(screenLoc, &screen, RL_SHADER_UNIFORM_VEC2, 1);
        rlSetUniform(framesLoc, &frames, RL_SHADER_UNIFORM_FLOAT, 1);
        rlSetUniform(radiusLoc, &MOUSE_INFLUENCE_RADIUS, RL_SHADER_UNIFORM_FLOAT, 1);
        rlSetUniform(strengthLoc, &strength, RL_SHADER_UNIFORM_FLOAT, 1);
        rlBindShaderBuffer(ssbo, 0);
        rlComputeShaderDispatch((PARTICLE_COUNT + 255) / 256, 1, 1);
        rlDisableShader();

        // Draw into the trail texture
        BeginTextureMode(trail);
        const float fade = 1.0f - powf(0.9f, frames);
        DrawRectangle(0, 0, width, height, Fade(BLACK, fade));  // fade old frames
        rlDrawRenderBatchActive();

        rlSetBlendFactors(RL_ONE, RL_ONE, RL_MAX);  // keep the brightest color
        BeginBlendMode(BLEND_CUSTOM);
        rlEnableShader(render.id);
        rlSetUniform(renderScreenLoc, &screen, RL_SHADER_UNIFORM_VEC2, 1);
        rlBindShaderBuffer(ssbo, 0);
        rlEnableVertexArray(vao);
        rlDrawVertexArrayInstanced(0, 6, PARTICLE_COUNT);
        rlDisableVertexArray();
        rlDisableShader();
        EndBlendMode();
        EndTextureMode();

        //Show the texture (negative height: render textures are flipped)
        BeginDrawing();
        ClearBackground(BLACK);
        DrawTextureRec(trail.texture, { 0, 0, screen.x, -screen.y }, { 0, 0 }, WHITE);
        DrawFPS(10, 10);
        EndDrawing();
    }

    UnloadRenderTexture(trail);
    rlUnloadVertexArray(vao);
    UnloadShader(render);
    rlUnloadShaderProgram(compute);
    rlUnloadShaderBuffer(ssbo);
    CloseWindow();
}