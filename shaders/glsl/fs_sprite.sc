$input v_texcoord0, v_color0, v_fxParams0, v_fxParams1, v_fxColor, v_fxParams2

#include <bgfx_shader.sh>

SAMPLER2D(s_texColor, 0);
// Optional per-sprite lamp map (R = painted lamp mask). Bound for ship and
// enemy art (see tools/make_lamp_masks.py); other sprites bind a white texel
// and the flag in u_spriteParams.z stays 0 so the map is ignored.
SAMPLER2D(s_texLamp, 1);

// x: 1/W, y: 1/H, z: W, w: H of the bound texture (rim sampling, UV scale).
uniform vec4 u_spriteTexel;
// x: V flip flag (vertex), y: time in seconds, z: lamp map bound flag, w: reserved.
uniform vec4 u_spriteParams;

// Per-sprite FX channels (see SpriteFx in SpriteBatch.h):
//   v_fxParams0.x = posterize bands (0 = off, 2..8 luminance bands)
//   v_fxParams0.y = saturation (1 = unchanged)
//   v_fxParams0.z = emissive gain (lit lamps self-illuminate for bloom)
//   v_fxParams0.w = neon rim strength (alpha-edge inner outline)
//   v_fxParams1.x = UV scroll U per second
//   v_fxParams1.y = UV scroll V per second
//   v_fxParams1.z = dissolve amount (0 = solid, 1 = gone) with a hot burn edge
//   v_fxParams1.w = emissive pulse amplitude
//   v_fxParams2.x = diffuse shade from the pseudo-3D bank/pitch transform (1 = flat)
//   v_fxParams2.y = specular glint on the banked hull (0 = none)
//   v_fxParams2.z = lamp blink strength (0 = steady, 1 = full on/off)
//   v_fxParams2.w = lamp blink rate (rad/s)
//   v_fxColor.rgb = rim / burn colour, v_fxColor.a = rim tint alpha
//   v_color0.rgb  = vertex tint, applied last so a desaturated texture
//                   (saturation 0) takes its hue from the tint (accent-coloured bolts)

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
    vec3 rgb = tex.rgb;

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
        rgb = mix(hot, rgb, burn);
    }

    // Posterize: quantize luminance into flat bands while preserving hue.
    float bands = v_fxParams0.x;
    if (bands > 0.5)
    {
        float l = lumaOf(rgb);
        float q = (floor(l * bands) + 0.5) / bands;
        rgb = rgb * (q / max(l, 0.0001));
    }

    // Saturation.
    float l2 = lumaOf(rgb);
    rgb = mix(vec3_splat(l2), rgb, v_fxParams0.y);

    // Pseudo-3D lighting from the banked quad transform: per-vertex diffuse
    // shade (curved-hull gradient + tilt away from the light) and a specular
    // glint on the side that catches the light. Flat sprites are (1, 0).
    rgb *= v_fxParams2.x;
    rgb += vec3(0.80, 0.92, 1.0) * v_fxParams2.y;

    // Lamp map: only pixels the mask marks as painted lamps count as lights.
    // Eyes, beaks, firing tubes and cockpit glass are painted out of the mask
    // (tools/make_lamp_masks.py), so neither the blink nor the emissive pass
    // ever touches them. Sprites without a lamp map keep the old luma-based
    // emissive and never blink.
    bool hasLampMap = u_spriteParams.z > 0.5;
    float lamp = hasLampMap ? smoothstep(0.15, 0.70, texture2D(s_texLamp, uv).r) : 0.0;

    // Blinking hull lamps: masked lamp pixels fade on and off in soft
    // asynchronous groups driven by a smooth spatial phase field, so every
    // lamp strip or ring has its own gentle blink. The emissive block below
    // then makes lit lamps bloom when they turn on.
    float blink = v_fxParams2.z;
    if (blink > 0.0001 && lamp > 0.0001)
    {
        vec2 p = uv * 6.0;
        vec2 cell = floor(p);
        vec2 f = fract(p);
        f = f * f * (vec2_splat(3.0) - 2.0 * f);
        float n00 = hash12(cell);
        float n10 = hash12(cell + vec2(1.0, 0.0));
        float n01 = hash12(cell + vec2(0.0, 1.0));
        float n11 = hash12(cell + vec2(1.0, 1.0));
        float h = mix(mix(n00, n10, f.x), mix(n01, n11, f.x), f.y);
        float rate = v_fxParams2.w * (0.65 + 0.7 * h);
        float wave = 0.5 + 0.5 * sin(time * rate + h * 6.2831853);
        float gate = smoothstep(0.32, 0.72, wave);
        float factor = mix(1.0 - 0.70 * blink, 1.0 + 1.20 * blink, gate);
        rgb *= mix(1.0, factor, lamp);
    }

    // Emissive: lit lamps self-illuminate so the bloom chain catches them (the
    // pulse term makes energy surfaces breathe); sprites without a lamp map
    // fall back to a luma mask over the whole sprite.
    float emissive = v_fxParams0.z;
    if (emissive > 0.0001)
    {
        float l = lumaOf(rgb);
        float mask = hasLampMap ? lamp : smoothstep(0.42, 0.92, l);
        float pulse = 1.0 + v_fxParams1.w * sin(time * 6.0 + (uv.x + uv.y) * 6.0);
        rgb = rgb + rgb * mask * emissive * pulse;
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
        rgb = rgb + v_fxColor.rgb * edge * rim;
    }

    // Vertex tint (and alpha) last: white tint leaves everything as-is, while
    // an accent tint recolours a desaturated sprite (weapon-coloured bolts).
    rgb = rgb * v_color0.rgb;
    float alpha = tex.a * v_color0.a;

    // Premultiplied output so the same shader works with both alpha blending
    // (ONE, INV_SRC_ALPHA) and additive blending (ONE, ONE).
    gl_FragColor = vec4(rgb * alpha, alpha);
}
