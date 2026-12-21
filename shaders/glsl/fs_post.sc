$input v_texcoord0

#include <bgfx_shader.sh>

// Final presentation pass: HDR scene target + combined bloom -> backbuffer.
// FXAA (optional) -> radial chromatic aberration -> adaptive sharpen ->
// exposure + bloom -> filmic shoulder -> contrast S-curve -> saturation /
// vibrance -> vignette -> optional scanlines -> film grain.
SAMPLER2D(s_sceneColor, 0);
SAMPLER2D(s_bloom, 1);

// x = bloom strength, y = exposure, z = vignette strength, w = grain strength
uniform vec4 u_postParams;
// x = chromatic aberration in scene texels at the screen edge,
// y = grain seed (frame time), z = FXAA enabled (0/1), w = scanline strength
uniform vec4 u_postParams2;
// x = saturation (1 = unchanged), y = contrast S-curve amount (0..1),
// z = adaptive sharpen amount (0 = off), w = vibrance (extra saturation on
// low-chroma pixels)
uniform vec4 u_postParams3;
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

// Contrast-adaptive sharpen (CAS-style): unsharp mask against the 4-tap
// neighbourhood, clamped to the local min/max so edges get crisper without
// bright halos or ringing.
vec3 sharpen(vec3 center, vec2 uv)
{
    float amount = u_postParams3.z;
    if (amount < 0.0001)
    {
        return center;
    }
    vec2 t = u_sceneTexel.xy;
    vec3 n = sampleScene(uv + vec2(0.0, -t.y));
    vec3 s = sampleScene(uv + vec2(0.0,  t.y));
    vec3 w = sampleScene(uv + vec2(-t.x, 0.0));
    vec3 e = sampleScene(uv + vec2( t.x, 0.0));
    vec3 blur = (n + s + w + e) * 0.25;
    vec3 mn = min(center, min(min(n, s), min(w, e)));
    vec3 mx = max(center, max(max(n, s), max(w, e)));
    return clamp(center + (center - blur) * amount, mn, mx);
}

// Filmic shoulder: linear up to the shoulder point (mids stay true to the
// authored colours), then an exponential roll-off that maps HDR highlights
// (emissive sprites above 1.0) smoothly to white instead of clipping.
vec3 tonemap(vec3 color)
{
    color = max(color, vec3_splat(0.0));
    vec3 shoulder = vec3_splat(0.62);
    vec3 range = vec3_splat(1.0) - shoulder;
    vec3 over = max(color - shoulder, vec3_splat(0.0));
    return min(color, shoulder) + range * (vec3_splat(1.0) - exp(-over / range));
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

    color = sharpen(color, uv);

    vec3 bloom = texture2D(s_bloom, uv).rgb;
    color = color * u_postParams.y + bloom * u_postParams.x;

    color = tonemap(color);
    color = clamp(color, vec3_splat(0.0), vec3_splat(1.0));

    // Contrast: subtle smoothstep S-curve around mid-grey.
    float contrast = u_postParams3.y;
    if (contrast > 0.0001)
    {
        color = mix(color, color * color * (vec3_splat(3.0) - 2.0 * color), contrast);
    }

    // Saturation + vibrance: luma-preserving, with an extra boost for
    // low-chroma pixels so pastel/neon surfaces gain colour without clipping
    // the already-saturated ones.
    float saturation = u_postParams3.x;
    float vibrance = u_postParams3.w;
    if (abs(saturation - 1.0) > 0.0001 || vibrance > 0.0001)
    {
        float l = luma(color);
        float mx = max(color.r, max(color.g, color.b));
        float mn = min(color.r, min(color.g, color.b));
        float chroma = mx > 0.0001 ? (mx - mn) / mx : 0.0;
        float boost = saturation + vibrance * (1.0 - chroma);
        color = mix(vec3_splat(l), color, boost);
    }
    color = clamp(color, vec3_splat(0.0), vec3_splat(1.0));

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
