#include "ParticleArt.h"
#include "raylib.h"
#include <vector>


using namespace std;


/**
 * @brief Represents a particle with position, velocity, and color.
 */
struct Particle {
    Vector2 pos;
    Vector2 vel;
	Color color;
};

const int PCOUNT = 1000;		// particles to create
const int VRANGE = 2;	// range for random velocities
int WINDOW_WIDTH = 0;
int WINDOW_HEIGHT = 0;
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
 */
void UpdateParticles() {
	for (int i = 0; i < PCOUNT; i++) {
		Particle& p = particles[i];
		p.pos.x += p.vel.x;
		p.pos.y += p.vel.y;
		// Vérifier les collisions avec les bords
		if (p.pos.x < 0 || p.pos.x > WINDOW_WIDTH) {
			p.vel.x *= -1;
		}
		if (p.pos.y < 0 || p.pos.y > WINDOW_HEIGHT) {
			p.vel.y *= -1;
		}
	}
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
	BeginBlendMode(BLEND_ADDITIVE);
	for (const Particle& p : particles) {
		DrawTextureV(glow, { p.pos.x - 8, p.pos.y - 8 }, Fade(p.color, 0.15f));
		DrawCircleV(p.pos, 1.5f, Fade(p.color, 0.6f));
	}
	EndBlendMode();
	EndTextureMode();

	BeginDrawing();
	ClearBackground(BLACK);
	DrawTextureRec(trail.texture, { 0, 0, (float)WINDOW_WIDTH, -(float)WINDOW_HEIGHT }, { 0, 0 }, WHITE);
	EndDrawing();
}


int main() {

	//Window configuration
	SetConfigFlags(FLAG_FULLSCREEN_MODE);
	InitWindow(0, 0, "Particles");

	WINDOW_WIDTH = GetScreenWidth();
	WINDOW_HEIGHT = GetScreenHeight();
    SetTargetFPS(60);

	//glow texture
	Image img = GenImageGradientRadial(16, 16, 0.0f, WHITE, BLANK);
	Texture2D glow = LoadTextureFromImage(img);
	UnloadImage(img);

	//trail texture
	RenderTexture2D trail = LoadRenderTexture(1280, 720);
	BeginTextureMode(trail);
	ClearBackground(BLACK);
	EndTextureMode();

	//particles initialization
	initParticles();

	while (!WindowShouldClose()) {
		UpdateParticles();
		DrawParticles(trail, glow);
	}

	//cleanup
	UnloadTexture(glow);
	UnloadRenderTexture(trail);
    CloseWindow();
}