#version 460
#extension GL_GOOGLE_include_directive : require
#ifdef RAY_TRACING
#extension GL_EXT_nonuniform_qualifier : require
#extension GL_EXT_ray_query : require
#endif
// Real3D polygons. Vertices arrive already in view space (GL convention);
// this only projects them with the viewport's reverse-Z frustum.
layout(location = 0) in vec3 in_pos;
layout(location = 1) in vec3 in_nrm;
layout(location = 2) in vec2 in_uv;
layout(location = 3) in vec4 in_color;   // RGBA8 unorm
layout(location = 4) in uint in_tex;
layout(location = 5) in uint in_flags;
layout(location = 6) in vec3 in_params;  // fixed shade, fog intensity, specular coefficient
layout(location = 7) in uint in_replace; // texture pack slot (0 = original texture)
layout(location = 8) in vec3 in_prev;    // position in the previous game frame

layout(push_constant) uniform Viewport {
    mat4 proj;
    vec4 sun;        // xyz direction (view space), w intensity
    vec4 fog_color;  // rgb, a = fog ambient
    vec4 params;     // ambient, fog density, fog start, interpolation of the previously
                     // displayed image (motion vectors for DLAA)
    vec4 quality;    // MSAA samples (negative in the translucent pass, -1000 in its depth
                     // pre-pass), max anisotropic taps
                     // (0 = no mipmaps), HUD shift (NDC), interpolation between the previous
                     // and current game frame
} vp;

layout(location = 0) out vec3 view_pos;
layout(location = 1) out vec3 normal;
layout(location = 2) out vec2 uv;
layout(location = 3) out vec4 color;
layout(location = 4) flat out uint tex;
layout(location = 5) flat out uint flags;
layout(location = 6) out vec3 params;
layout(location = 7) flat out uint replace;
layout(location = 8) out vec4 clip_now;    // this image and the previous one, for motion vectors
layout(location = 9) out vec4 clip_before;

// The translucent pass must land exactly on the depth its pre-pass wrote
invariant gl_Position;

void main() {
    // Displays faster than the game: positions in between its frames
    vec3 pos = mix(in_prev, in_pos, vp.quality.w);
    view_pos = pos;
    normal = in_nrm;
    uv = in_uv;
    color = in_color;
    tex = in_tex;
    flags = in_flags;
    params = in_params;
    replace = in_replace;
    gl_Position = vp.proj * vec4(pos, 1.0);
    // Layered polygons (the Real3D's decals: the start line's band and
    // checks, the walls' banners) lie on the surface under them, in the same
    // plane or just off it (17.7 fixed point vertices: ~1/128 unit), and must
    // win against it whatever the order: pulled towards the viewer by 1/512
    // of their depth (reverse Z: larger is nearer), as Supermodel's New3D
    // does. Without it the surface under them won and they went missing
    if ((in_flags & 2097152u) != 0u) gl_Position.z *= 1.0 + 1.0 / 512.0;
    vec4 before = vp.proj * vec4(mix(in_prev, in_pos, vp.params.w), 1.0);
    clip_now = gl_Position;
    clip_before = before;
}
