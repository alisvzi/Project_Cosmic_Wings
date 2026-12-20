$input v_texcoord0

#include <bgfx_shader.sh>

// x = time in seconds
// y = viewport aspect ratio (width / height)
// z = star scroll speed
// w = nebula intensity (0 disables the nebula layer)
uniform vec4 u_bgParams;

float hash21(vec2 p)
{
    vec3 p3 = fract(vec3(p.x, p.y, p.x) * 0.1031);
    p3 = p3 + vec3_splat(dot(p3, p3.yzx + vec3(33.33, 33.33, 33.33)));
    return fract((p3.x + p3.y) * p3.z);
}

float valueNoise(vec2 p)
{
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * (vec2_splat(3.0) - 2.0 * f);
    float a = hash21(i);
    float b = hash21(i + vec2(1.0, 0.0));
    float c = hash21(i + vec2(0.0, 1.0));
    float d = hash21(i + vec2(1.0, 1.0));
    return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}

float fbm(vec2 p)
{
    float sum = 0.0;
    float amp = 0.5;
    for (int i = 0; i < 4; ++i)
    {
        sum = sum + amp * valueNoise(p);
        p = p * 2.03 + vec2(17.3, 9.1);
        amp = amp * 0.5;
    }
    return sum;
}

vec3 starLayer(vec2 uv, float scale, float threshold, float seed, float speed)
{
    vec2 p = uv * scale + vec2(seed * 13.7, seed * 7.3 + u_bgParams.x * speed);
    vec2 cell = floor(p);
    vec2 local = fract(p);

    float h = hash21(cell + vec2(seed, seed * 0.5));
    vec2 offset = vec2(hash21(cell + vec2(1.3, 4.7)), hash21(cell + vec2(8.1, 2.9)));
    vec2 starPos = vec2(0.2, 0.2) + offset * 0.6;
    float dist = length(local - starPos);
    float disc = 1.0 - smoothstep(0.0, 0.09, dist);
    float present = step(threshold, h);
    float twinkle = 0.65 + 0.35 * sin(u_bgParams.x * (2.0 + h * 5.0) + h * 31.0);
    float intensity = disc * present * twinkle * (0.4 + 0.6 * h);
    vec3 tint = mix(vec3(0.65, 0.78, 1.0), vec3(1.0, 0.86, 0.72), hash21(cell + vec2(3.1, 5.7)));
    return tint * intensity;
}

void main()
{
    vec2 uv = v_texcoord0;
    float aspect = u_bgParams.y;
    vec2 p = vec2((uv.x - 0.5) * aspect, uv.y - 0.5);

    float t = u_bgParams.x * 0.015;
    vec2 np = p * 2.2 + vec2(t, -t * 0.6);
    float n1 = fbm(np);
    float n2 = fbm(np * 1.9 + vec2(5.2, 1.3) + vec2(-t * 0.8, t * 0.3));

    vec3 col = vec3(0.012, 0.018, 0.045);
    float nebulaMask = smoothstep(0.42, 0.85, n1 * 0.65 + n2 * 0.55);
    col = col + vec3(0.10, 0.16, 0.42) * nebulaMask * u_bgParams.w;
    col = col + vec3(0.36, 0.10, 0.38) * smoothstep(0.55, 0.95, n2) * u_bgParams.w * 0.8;

    vec2 suv = vec2(uv.x * aspect, uv.y);
    col = col + starLayer(suv, 26.0, 0.80, 1.0, 0.35);
    col = col + starLayer(suv, 58.0, 0.86, 2.0, 0.70) * 0.8;
    col = col + starLayer(suv, 110.0, 0.90, 3.0, 1.20) * 0.6;

    float vignette = 1.0 - 0.35 * dot(p, p) * 1.6;
    col = col * max(vignette, 0.0);
    gl_FragColor = vec4(col, 1.0);
}
