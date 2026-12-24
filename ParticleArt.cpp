#include "ParticleArt.h"
#include "raylib.h"
#include "raymath.h"
#include <vector>
#include <cmath>
#include "rlgl.h"
#include <algorithm>
#include <execution>

using namespace std;


/**
 * @brief Represents a particle with position, velocity, and color.
 */
struct Particle {
    Vector2 pos;
    Vector2 vel;
	Color color;
};

const int PCOUNT = 100000;		// particles to create
const int VRANGE = 2;	// range for random velocities
const int TARGET_FPS = 1000;	// target frames per second
const float REFERENCE_FPS = 60.0f;  // base des réglages de vitesse
int WINDOW_WIDTH = 0;
int WINDOW_HEIGHT = 0;
int MOUSE_INFLUENCE_RADIUS = 500;	// radius of mouse influence
// window height
vector<Particle> particles;			// vector to hold all particles


/**
*@brief Generates a random float between the specified minimum and maximum values.
*
* @param min The minimum value.
* @param max The maximum value.
* @return A random float between min and max.
*/
float RandomFloat(float min, float max) {
    float t = GetRandomValue(0, 10000) / 10000.0f;  // entre 0 et 1
    return min + t * (max - min);
}

/**
 * @brief Generates a random color between blue and violet using HSV color space.
 *
 * @return A random Color object.
 */
Color RandomColor() {
	return ColorFromHSV(RandomFloat(180, 300), 0.8f, 1.0f);
}

/**
 * @brief Initialises the particles with random positions, velocities, and colors.
 *
 * @param particles The vector of particles to initialize.
 * @param particleCount The number of particles to create.
 * @param baseVelocityRange The range for the random velocities of the particles.
 */
void initParticles() {
	for (int i = 0; i < PCOUNT; i++) {
		Particle p;
		p.pos = { RandomFloat(0, WINDOW_WIDTH), RandomFloat(0, WINDOW_HEIGHT) };
		p.vel = { RandomFloat(-VRANGE, VRANGE), RandomFloat(-VRANGE, VRANGE) };
		p.color = RandomColor();
		particles.push_back(p);
	}
}

/**
 * @brief Updates the positions of the particles, checks for collisions with the window edges. Only does logic, no drawing.
 * @param mousePos The current position of the mouse.
 * @param deltaTime The time elapsed since the last frame.
 */
void UpdateParticles(Vector2 mousePos, float deltaTime) {

	const float frames = deltaTime * REFERENCE_FPS;
	const float damping = powf(0.99f, frames);
	const float radius = (float)MOUSE_INFLUENCE_RADIUS;

	// clic gauche : attire, clic droit : repousse, rien : neutre
	float mouseSign = 0.0f;
	if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))  mouseSign += 1.0f;
	if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) mouseSign -= 1.0f;


	// Update particles in parallel using std::for_each with execution policy
	for_each(execution::par, particles.begin(), particles.end(), [=](Particle& p) {

		//Mouse Influence
		Vector2 direction = Vector2Subtract(mousePos, p.pos);
		float d2 = Vector2LengthSqr(direction);
		if (mouseSign != 0.0f && d2 < radius * radius) {
			float strength = 1.0f - sqrtf(d2) / radius;
			Vector2 force = Vector2Scale(Vector2Normalize(direction), strength * 0.5f * frames * mouseSign);
			p.vel = Vector2Add(p.vel, force);
		}

		// brakes and clamping velocity
		p.vel = Vector2ClampValue(Vector2Scale(p.vel, damping), 0.0f, 8.0f);
		p.pos = Vector2Add(p.pos, Vector2Scale(p.vel, frames));

		// Wrap around the screen edges
		if (p.pos.x < 0) { p.pos.x = (float)WINDOW_WIDTH; }
		if (p.pos.x > WINDOW_WIDTH) { p.pos.x = 0; }
		if (p.pos.y < 0) { p.pos.y = (float)WINDOW_HEIGHT; }
		if (p.pos.y > WINDOW_HEIGHT) { p.pos.y = 0; }
	});
}

/**
 * @brief Draws the particles on the screen.
 *
 * @param trail The render texture to draw the particles on.
 * @param glow The texture used to create a glowing effect around each particle.
 */
void DrawParticles(RenderTexture2D trail, Texture2D glow) {
	BeginTextureMode(trail);
	DrawRectangle(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, Fade(BLACK, 0.1f));
	rlSetBlendFactors(RL_ONE, RL_ONE, RL_MAX);
	BeginBlendMode(BLEND_CUSTOM);
	for (const Particle& p : particles) {
		DrawTextureV(glow, { p.pos.x - 8, p.pos.y - 8 }, p.color);
	}
	EndBlendMode();
	EndTextureMode();

	BeginDrawing();
	ClearBackground(BLACK);
	DrawTextureRec(trail.texture, { 0, 0, (float)WINDOW_WIDTH, -(float)WINDOW_HEIGHT }, { 0, 0 }, WHITE);

	DrawFPS(10, 10); // Display FPS in the top-left corner
	EndDrawing();
}


int main() {

	//Window configuration
	SetConfigFlags(FLAG_FULLSCREEN_MODE);
	InitWindow(0, 0, "Particles");

	WINDOW_WIDTH = GetScreenWidth();
	WINDOW_HEIGHT = GetScreenHeight();
    SetTargetFPS(TARGET_FPS);

	//glow texture
	Image img = GenImageGradientRadial(16, 16, 0.0f, Color{ 150, 150, 150, 255 }, BLACK);
	ImageDrawCircle(&img, 8, 8, 2, WHITE);

	Texture2D glow = LoadTextureFromImage(img);
	UnloadImage(img);

	//trail texture
	RenderTexture2D trail = LoadRenderTexture(WINDOW_WIDTH, WINDOW_HEIGHT);
	BeginTextureMode(trail);
	ClearBackground(BLACK);
	EndTextureMode();

	//particles initialization
	initParticles();

	while (!WindowShouldClose()) {

		Vector2 mousePos = GetMousePosition();
		float deltaTime = GetFrameTime();

		UpdateParticles(mousePos, deltaTime);
		DrawParticles(trail, glow);
	}

	//cleanup
	UnloadTexture(glow);
	UnloadRenderTexture(trail);
    CloseWindow();
}