// Geometry shading (WP2.3 steps 3 to 5).
//
// Depth is written here rather than interpolated, because the hardware's depth is 1/w and Vulkan's
// depth range is not: the logarithm spreads 1/w over the available precision the way the PowerVR
// does. Writing gl_FragDepth costs early-Z, which is the trade Flycast makes too.
//
// How the texture and the vertex colour combine is the TSP word's shading instruction. The four
// modes are the hardware's: "decal" means the texture replaces the colour, "modulate" means it
// multiplies it, and the two "alpha" variants also use the vertex colour's alpha.
#version 450

layout(push_constant) uniform Push {
    vec2 scale;
    vec2 offset;
    int mode;         // bit 0-1 shading instruction, 2 textured, 3 ignore texture alpha,
                      // 4 offset colour, 5 alpha test, 6 use alpha
    float alpha_ref;  // punch-through threshold, from the hardware's own register
    vec4 fog_vert;    // FOG_COL_VERT: per-vertex fog blends toward it by the offset alpha
    vec4 fog_ram;     // FOG_COL_RAM: table fog's colour
    vec4 clip;        // mode bit 9: discard inside this rectangle (user tile clip mode 3)
    vec4 lighting;    // guest time and guest pixels per output pixel
}
push;
// mode bits 7-8: the TSP fog control (dreamcomp): 0 table, 1 per vertex, 2 none, 3 table alpha.

layout(set = 0, binding = 0) uniform sampler2D tex;

layout(location = 0) in vec4 v_base;
layout(location = 1) in vec4 v_offset;
layout(location = 2) in vec3 v_uv;
layout(location = 3) in float v_fog;

layout(location = 0) out vec4 o_colour;

layout(set = 1, binding = 0) uniform sampler2D sceneDepth;

// RG and BA are little-endian pairs. Reject large depth jumps so distant
// scenery will not acquire a halo along foreground silhouettes.
vec2 sampleDepth(vec2 pixel, float invW) {
    vec4 packedZ = textureLod(sceneDepth, pixel / vec2(textureSize(sceneDepth, 0)), 0.);
    const vec2 unpackZ = vec2(255., 65280.) / 4000000.;
    float receiver = packedZ.a * (255. / 20000.) / max(.001, packedZ.b);
    float shadow = packedZ.b * (1. - smoothstep(.10,.31,abs(receiver / invW - 1.)));
    return vec2(dot(packedZ.rg, unpackZ), shadow);
}

float horizon(float delta) {
    return smoothstep(.003, .055, delta) * (1. - smoothstep(.10, .36, delta));
}

vec3 illuminate(vec3 base, float invW) {
    vec2 pixel = gl_FragCoord.xy * push.lighting.yz * .5;
    // Opposite pairs cancel the slope of a flat surface. Two radii keep
    // short contact detail while giving broad corners a softer falloff.
    // Quality 0/1/2 selects zero, two or four pairs. Low shadows use
    // just the filtered center. High shadows share the AO neighborhood.
    int pairs = ((push.mode >> 13) & 3) * 2;
    int shadows = (push.mode >> 15) & 3;
    float ao = 0.;
    float shadow = 0.;
    const vec2 dirs[4] = vec2[4](vec2(1,0), vec2(0,1), vec2(1,1), vec2(1,-1));
    for (int i = 0; i < (shadows == 2 ? 4 : pairs); ++i) {
        vec2 d = dirs[i] * (i < 2 ? 1.4 : 2.8);
        vec2 a = sampleDepth(pixel + d, invW);
        vec2 b = sampleDepth(pixel - d, invW);
        float nearZ = max(a.x,b.x) / invW - 1.;
        float farZ = min(a.x,b.x) / invW - 1.;
        if (i < pairs) ao += horizon(nearZ + max(farZ, -.93 * nearZ));
        shadow += a.y + b.y;
    }
    float core = shadows == 0 ? 0. : sampleDepth(pixel, invW).y;
    // Approximate view normal from reciprocal depth derivatives. Keep the
    // original vertex lighting dominant and leave the UI outside this path.
    vec2 slope = vec2(dFdx(invW), dFdy(invW)) * 440. / (invW * push.lighting.yz);
    vec3 n = normalize(vec3(slope, 1.));
    float light = dot(n, vec3(-.48, -.76, .44));
    vec3 tint = mix(vec3(.94,.97,1.02), vec3(1.13,1.085,1.015), light*.5+.5);
    if ((push.mode & 1024) == 0) tint = vec3(1.);
    float shade = shadows == 2 ? .24*core + .016*shadow : .36*core;
    return base * tint * (1. - (pairs == 2 ? .124 : .062) * ao) * (1. - shade);
}

void main() {
    if ((push.mode & 512) != 0 && gl_FragCoord.x >= push.clip.x && gl_FragCoord.x < push.clip.z &&
        gl_FragCoord.y >= push.clip.y && gl_FragCoord.y < push.clip.w)
        discard;
    const float inv_w = v_uv.z;
    vec4 base = v_base / inv_w;
    vec4 offset_colour = v_offset / inv_w;
    // "Use alpha" clear means the surface is opaque however its colours are encoded: the vertex
    // alpha is data for something else and must not reach the blender. Crazy Taxi's title logo is
    // in the translucent list with this clear on every polygon, and honouring the alpha instead
    // blends the whole logo into the background.
    if ((push.mode & 64) == 0)
        base.a = 1.0;
    vec4 colour = base;
    const int fog = (push.mode >> 7) & 3;
    // As Flycast's shader: fog mode 3 replaces the colour with the fog colour and the table's
    // factor as alpha, before the texture is applied.
    if (fog == 3)
        colour = vec4(push.fog_ram.rgb, v_fog);

    if ((push.mode & 4) != 0) {
        vec2 uv = v_uv.xy / inv_w;
        float t = push.lighting.x;
        float crest = 0.;
        if ((push.mode & 4096) != 0) {
            vec2 waves = sin(uv.yx * vec2(37.,28.) + vec2(1.9,-1.45)*t
                           + sin(uv * 14. + t));
            uv += waves * .008;
            crest = smoothstep(.96, 1.95, waves.x + waves.y);
        }
        vec4 texel = texture(tex, uv);
        if ((push.mode & 4096) != 0) {
            texel.rgb = texel.rgb * vec3(.90,1.09,1.16) + vec3(.14,.20,.22)*crest;
            texel.a = mix(texel.a, 1., .16*crest*texel.a);
        }
        if ((push.mode & 8) != 0)
            texel.a = 1.0;
        const int shading = push.mode & 3;
        if (shading == 0) {  // decal
            colour = vec4(texel.rgb, texel.a);
        } else if (shading == 1) {  // modulate
            colour = vec4(texel.rgb * base.rgb, texel.a);
        } else if (shading == 2) {  // decal, blended by the texture's alpha
            colour = vec4(mix(base.rgb, texel.rgb, texel.a), base.a);
        } else {  // modulate, alphas multiplied
            colour = vec4(texel.rgb * base.rgb, texel.a * base.a);
        }
    }
    if ((push.mode & 16) != 0)
        colour.rgb += offset_colour.rgb;

    if ((push.mode & (1024 | (15 << 13))) != 0) colour.rgb = illuminate(colour.rgb, inv_w);

    // Fog after the colour is complete (Flycast shaders.cpp, after colorClamp).
    if (fog == 0)
        colour.rgb = mix(colour.rgb, push.fog_ram.rgb, clamp(v_fog, 0.0, 1.0));
    else if (fog == 1 && (push.mode & 16) != 0)
        colour.rgb = mix(colour.rgb, push.fog_vert.rgb, clamp(offset_colour.a, 0.0, 1.0));

    // Punch-through polygons are opaque geometry with holes in it: the hardware keeps or discards
    // a pixel outright rather than blending, so the list can be drawn with depth writes on and in
    // any order. Anything at or below the threshold is not drawn at all.
    if ((push.mode & 32) != 0) {
        // As Flycast: the test sees the alpha at 8 bits, and what passes is opaque.
        colour.a = round(colour.a * 255.0) / 255.0;
        if (colour.a < push.alpha_ref)
            discard;
        colour.a = 1.0;
    }

    o_colour = clamp(colour, 0.0, 1.0);

    const float w = 100000.0 * inv_w;
    gl_FragDepth = log2(1.0 + max(w, -0.999999)) / 34.0;
}
