$input v_texcoord0

#include <bgfx_shader.sh>

// Final presentation pass: scene target + five bloom levels -> backbuffer.
// FXAA (optional) -> radial chromatic aberration -> additive bloom ->
// soft-shoulder tonemap -> vignette -> optional scanlines -> film grain.
SAMPLER2D(s_sceneColor, 0);
SAMPLER2D(s_bloom0, 1);
SAMPLER2D(s_bloom1, 2);
SAMPLER2D(s_bloom2, 3);
SAMPLER2D(s_bloom3, 4);
SAMPLER2D(s_bloom4, 5);

// x = bloom strength, y = exposure, z = vignette strength, w = grain strength
uniform vec4 u_postParams;
// x = chromatic aberration in scene texels at the screen edge,
// y = grain seed (frame time), z = FXAA enabled (0/1), w = scanline strength
uniform vec4 u_postParams2;
// xy = 1 / scene size, zw = scene size in pixels
uniform vec4 u_sceneTexel;

float luma(vec3 color)
{
    return dot(color, vec3(0.299, 0.587, 0.114));
}

vec3 sampleScene(vec2 uv)
{
    return texture2D(s_sceneColor, clamp(uv, vec2(0.0, 0.0), vec2(1.0, 1.0))).rgb;
}

// Compact luma-based FXAA (edge direction + 2-tap/4-tap blend).
vec3 fxaa(vec2 uv)
{
    vec2 t = u_sceneTexel.xy;
    vec3 rgbM = sampleScene(uv);
    vec3 rgbNW = sampleScene(uv + vec2(-1.0, -1.0) * t);
    vec3 rgbNE = sampleScene(uv + vec2(1.0, -1.0) * t);
    vec3 rgbSW = sampleScene(uv + vec2(-1.0, 1.0) * t);
    vec3 rgbSE = sampleScene(uv + vec2(1.0, 1.0) * t);

    float lM = luma(rgbM);
    float lNW = luma(rgbNW);
    float lNE = luma(rgbNE);
    float lSW = luma(rgbSW);
    float lSE = luma(rgbSE);

    float lMin = min(lM, min(min(lNW, lNE), min(lSW, lSE)));
    float lMax = max(lM, max(max(lNW, lNE), max(lSW, lSE)));

    vec2 dir = vec2(-((lNW + lNE) - (lSW + lSE)), (lNW + lSW) - (lNE + lSE));
    float dirReduce = max((lNW + lNE + lSW + lSE) * 0.25 * 0.125, 0.0078125);
    float rcpDirMin = 1.0 / (min(abs(dir.x), abs(dir.y)) + dirReduce);
    dir = clamp(dir * rcpDirMin, vec2_splat(-8.0), vec2_splat(8.0)) * t;

    vec3 rgbA = 0.5 * (sampleScene(uv + dir * (1.0 / 3.0 - 0.5))
                     + sampleScene(uv + dir * (2.0 / 3.0 - 0.5)));
    vec3 rgbB = rgbA * 0.5 + 0.25 * (sampleScene(uv + dir * -0.5)
                                   + sampleScene(uv + dir * 0.5));

    float lB = luma(rgbB);
    if (lB < lMin || lB > lMax)
    {
        return rgbA;
    }
    return rgbB;
}

// Soft-shoulder tonemap: linear below the shoulder, asymptotic to white above.
vec3 tonemap(vec3 color)
{
    vec3 shoulder = vec3_splat(0.75);
    vec3 over = max(color - shoulder, vec3_splat(0.0));
    return min(color, shoulder) + (over / (vec3_splat(1.0) + over)) * 0.25;
}

float hash12(vec2 p)
{
    vec3 p3 = fract(vec3(p.x, p.y, p.x) * 0.1031);
    p3 = p3 + vec3_splat(dot(p3, p3.yzx + vec3_splat(33.33)));
    return fract((p3.x + p3.y) * p3.z);
}

void main()
{
    vec2 uv = v_texcoord0;
    vec2 texel = u_sceneTexel.xy;

    vec3 color = sampleScene(uv);
    if (u_postParams2.z > 0.5)
    {
        color = fxaa(uv);
    }

    float aberration = u_postParams2.x;
    if (aberration > 0.0001)
    {
        vec2 offset = (uv - vec2_splat(0.5)) * 2.0 * aberration * texel;
        color = vec3(sampleScene(uv + offset).r, color.g, sampleScene(uv - offset).b);
    }

    vec3 bloom = texture2D(s_bloom0, uv).rgb * 0.32
               + texture2D(s_bloom1, uv).rgb * 0.28
               + texture2D(s_bloom2, uv).rgb * 0.24
               + texture2D(s_bloom3, uv).rgb * 0.20
               + texture2D(s_bloom4, uv).rgb * 0.16;
    color = color * u_postParams.y + bloom * u_postParams.x;

    color = tonemap(max(color, vec3_splat(0.0)));

    vec2 centered = (uv - vec2_splat(0.5)) * vec2(1.25, 1.0);
    float vignette = 1.0 - u_postParams.z * smoothstep(0.35, 0.95, length(centered));
    color *= vignette;

    float scanline = u_postParams2.w;
    if (scanline > 0.0001)
    {
        float pattern = 0.5 + 0.5 * sin(uv.y * u_sceneTexel.w * 6.2831853);
        color *= 1.0 - scanline * pattern;
    }

    float grain = u_postParams.w;
    if (grain > 0.0001)
    {
        vec2 cell = floor(uv * u_sceneTexel.zw);
        float n = hash12(cell + vec2_splat(u_postParams2.y));
        color += (n - 0.5) * grain;
    }

    gl_FragColor = vec4(clamp(color, vec3_splat(0.0), vec3_splat(1.0)), 1.0);
}
