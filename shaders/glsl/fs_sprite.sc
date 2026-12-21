$input v_texcoord0, v_color0, v_fxParams0, v_fxParams1, v_fxColor

#include <bgfx_shader.sh>

SAMPLER2D(s_texColor, 0);

// x: 1/W, y: 1/H, z: W, w: H of the bound texture (rim sampling, UV scale).
uniform vec4 u_spriteTexel;
// x: V flip flag (vertex), y: time in seconds, z/w reserved.
uniform vec4 u_spriteParams;

// Per-sprite FX channels (see SpriteFx in SpriteBatch.h):
//   v_fxParams0.x = posterize bands (0 = off, 2..8 luminance bands)
//   v_fxParams0.y = saturation (1 = unchanged)
//   v_fxParams0.z = emissive gain (bright pixels self-illuminate for bloom)
//   v_fxParams0.w = neon rim strength (alpha-edge inner outline)
//   v_fxParams1.x = UV scroll U per second
//   v_fxParams1.y = UV scroll V per second
//   v_fxParams1.z = dissolve amount (0 = solid, 1 = gone) with a hot burn edge
//   v_fxParams1.w = emissive pulse amplitude
//   v_fxColor.rgb = rim / burn colour, v_fxColor.a = rim tint alpha

float lumaOf(vec3 c)
{
    return dot(c, vec3(0.2126, 0.7152, 0.0722));
}

float hash12(vec2 p)
{
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 = p3 + vec3_splat(dot(p3, p3.yzx + vec3_splat(33.33)));
    return fract((p3.x + p3.y) * p3.z);
}

void main()
{
    float time = u_spriteParams.y;
    vec2 uv = v_texcoord0 + v_fxParams1.xy * time;

    vec4 tex = texture2D(s_texColor, uv);
    vec4 color = tex * v_color0;

    // Dissolve: noise threshold with a hot burn rim on the remaining edge.
    float dissolve = v_fxParams1.z;
    if (dissolve > 0.0001)
    {
        float n = hash12(floor(uv * vec2_splat(112.0)));
        float threshold = dissolve * 1.08;
        if (n < threshold)
        {
            discard;
        }
        float burn = smoothstep(threshold, threshold + 0.09, n);
        vec3 hot = v_fxColor.rgb * 2.4 + vec3(0.35, 0.22, 0.08);
        color.rgb = mix(hot, color.rgb, burn);
    }

    // Posterize: quantize luminance into flat bands while preserving hue.
    float bands = v_fxParams0.x;
    if (bands > 0.5)
    {
        float l = lumaOf(color.rgb);
        float q = (floor(l * bands) + 0.5) / bands;
        color.rgb = color.rgb * (q / max(l, 0.0001));
    }

    // Saturation.
    float l2 = lumaOf(color.rgb);
    color.rgb = mix(vec3_splat(l2), color.rgb, v_fxParams0.y);

    // Emissive: bright pixels (luma mask) self-illuminate so the bloom chain
    // catches them; the pulse term makes energy surfaces breathe.
    float emissive = v_fxParams0.z;
    if (emissive > 0.0001)
    {
        float l = lumaOf(color.rgb);
        float mask = smoothstep(0.42, 0.92, l);
        float pulse = 1.0 + v_fxParams1.w * sin(time * 6.0 + (uv.x + uv.y) * 6.0);
        color.rgb = color.rgb + color.rgb * mask * emissive * pulse;
    }

    // Neon rim: inner outline where the alpha channel drops to a neighbour,
    // tinted with the rim colour.
    float rim = v_fxParams0.w * v_fxColor.a;
    if (rim > 0.0001 && tex.a > 0.02)
    {
        vec2 d = u_spriteTexel.xy * 2.5;
        float aN = texture2D(s_texColor, uv + vec2(0.0, d.y)).a;
        float aS = texture2D(s_texColor, uv - vec2(0.0, d.y)).a;
        float aE = texture2D(s_texColor, uv + vec2(d.x, 0.0)).a;
        float aW = texture2D(s_texColor, uv - vec2(d.x, 0.0)).a;
        float aMin = min(min(aN, aS), min(aE, aW));
        float edge = clamp((tex.a - aMin) * 3.0, 0.0, 1.0);
        color.rgb = color.rgb + v_fxColor.rgb * edge * rim;
    }

    // Premultiplied output so the same shader works with both alpha blending
    // (ONE, INV_SRC_ALPHA) and additive blending (ONE, ONE).
    gl_FragColor = vec4(color.rgb * color.a, color.a);
}
