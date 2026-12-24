#pragma once

// Physics: moves every particle stored in the SSBO.
inline const char* COMPUTE_CODE = R"(#version 430
layout(local_size_x = 256) in;

struct Particle { vec2 pos; vec2 vel; vec4 color; };
layout(std430, binding = 0) buffer Particles { Particle particles[]; };

uniform vec2 uMouse;
uniform vec2 uScreen;
uniform float uFrames;
uniform float uRadius;
uniform float uStrength;

void main() {
    uint i = gl_GlobalInvocationID.x;
    if (i >= particles.length()) return;
    Particle p = particles[i];

    // mouse attraction
    vec2 dir = uMouse - p.pos;
    float d = length(dir);
    if (d < uRadius && d > 0.0)
        p.vel += (dir / d) * (1.0 - d / uRadius) * 0.5 * uFrames * uStrength;

    // friction and speed limit
    p.vel *= pow(0.99, uFrames);
    float speed = length(p.vel);
    if (speed > 8.0) p.vel *= 8.0 / speed;
    p.pos += p.vel * uFrames;

    // wrap around the screen edges
    if (p.pos.x < 0.0) p.pos.x = uScreen.x;
    else if (p.pos.x > uScreen.x) p.pos.x = 0.0;
    if (p.pos.y < 0.0) p.pos.y = uScreen.y;
    else if (p.pos.y > uScreen.y) p.pos.y = 0.0;

    particles[i] = p;
})";

// Draws one small square (two triangles) per particle.
inline const char* VERTEX_CODE = R"(#version 430
struct Particle { vec2 pos; vec2 vel; vec4 color; };
layout(std430, binding = 0) readonly buffer Particles { Particle particles[]; };

uniform vec2 uScreen;
out vec2 offset;
out vec4 color;

const vec2 corners[6] = vec2[](
    vec2(-1,-1), vec2(1,-1), vec2(1,1),
    vec2(-1,-1), vec2(1,1), vec2(-1,1));

void main() {
    Particle p = particles[gl_InstanceID];
    vec2 center = vec2(p.pos.x / uScreen.x * 2.0 - 1.0,
                       1.0 - p.pos.y / uScreen.y * 2.0);
    offset = corners[gl_VertexID] * 2.0;   // half size in pixels
    color = p.color;
    gl_Position = vec4(center + offset / uScreen * 2.0, 0.0, 1.0);
})";

// Turns the square into a dot with a halo.
inline const char* FRAGMENT_CODE = R"(#version 430
in vec2 offset;
in vec4 color;
out vec4 finalColor;

void main() {
    float d = length(offset);
    float glow = d < 2.0 ? 1.0                      // core radius
                         : 0.6 * max(1.0 - d / 2.0, 0.0);  // halo strength
    finalColor = vec4(color.rgb * glow, 1.0);
})";