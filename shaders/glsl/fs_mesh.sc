$input v_normal, v_texcoord0, v_color0, v_accent

#include <bgfx_shader.sh>

SAMPLER2D(s_texColor, 0);

// rgb = material base color multiplier, a = gloss multiplier (material
// roughness for meshes without a paint-colour channel, 1.0 otherwise)
uniform vec4 u_meshColor;
// xyz = world-space direction towards the light, w = ambient factor
uniform vec4 u_lightDir;
// rgb = material emissive factor, w = emissive gain (lamps only)
uniform vec4 u_meshEmissive;
// rgb = rim light colour, w = rim strength (fresnel silhouette edge)
uniform vec4 u_meshParams;
// x = time (s), y = lamp blink strength, z = cel bands (0 = smooth), w = specular gain
uniform vec4 u_meshParams2;
// rgb = player accent colour, w = accent tint strength (COLOR_1.x)
uniform vec4 u_meshAccent;
// x = output alpha / opacity, y = unlit emissive-only FX flag (flames, halos,
// energy rings: no diffuse, specular or rim - just their emissive colour)
uniform vec4 u_meshMaterial;

// Vertex channels (see assets::Vertex):
//   v_color0.rgb = paint colour, v_color0.a = gloss (0 matte .. 1 mirror)
//   v_accent.x   = accent tint weight (player colour), v_accent.y = lamp blink
//                  weight, v_accent.z = lamp blink phase (0..1),
//                  v_accent.w = emissive pulse weight

void main()
{
    // Emissive lamps / FX: material emissive * paint, with a gentle pulse
    // (v_accent.w) and optional asynchronous on/off blink (y/z).
    vec3 emissive = u_meshEmissive.rgb * u_meshEmissive.w * v_color0.rgb;
    emissive = mix(emissive, emissive * u_meshAccent.rgb, v_accent.x * u_meshAccent.w);
    float time = u_meshParams2.x;
    float pulse = 1.0 + v_accent.w * 0.14 * sin(time * 7.0 + v_accent.z * 6.2831853);
    float wave = 0.5 + 0.5 * sin(time * 3.2 + v_accent.z * 6.2831853);
    float gate = smoothstep(0.30, 0.70, wave);
    float blink = mix(1.0, mix(0.22, 1.55, gate), clamp(v_accent.y * u_meshParams2.y, 0.0, 1.0));
    vec3 glow = emissive * pulse * blink;

    if (u_meshMaterial.y > 0.5)
    {
        // Unlit FX (engine plumes, energy rings, runes, halos).
        gl_FragColor = vec4(glow, u_meshMaterial.x);
        return;
    }

    vec3 n = normalize(v_normal);
    vec3 l = normalize(u_lightDir.xyz);

    // Diffuse with optional cel banding (crisp anti-aliased bands matching the
    // sprite posterize pass, so the 3D ship and 2D enemies share one look).
    float ndl = max(dot(n, l), 0.0);
    float bands = u_meshParams2.z;
    if (bands > 0.5)
    {
        float scaled = ndl * bands;
        float q = (floor(scaled) + smoothstep(0.35, 0.65, fract(scaled))) / bands;
        ndl = mix(ndl, q, 0.75);
    }

    // Hemisphere ambient: surfaces turned towards the camera (the top of the
    // hull in the top-down view) get a little more fill than the underside.
    float hemi = 0.5 + 0.5 * n.z;
    float ambient = u_lightDir.w;
    float light = ambient * (0.72 + 0.28 * hemi) + (1.0 - ambient) * ndl;

    // Paint: vertex colour (rgb = paint, a = gloss) * material base * texture.
    vec4 tex = texture2D(s_texColor, v_texcoord0);
    vec3 paint = v_color0.rgb * u_meshColor.rgb * tex.rgb;
    // Accent parts take the player's accent colour (cyan / amber Raptor).
    paint = mix(paint, paint * u_meshAccent.rgb, v_accent.x * u_meshAccent.w);

    vec3 color = paint * light;

    // Specular: Blinn-Phong against the orthographic view axis (+Z towards the
    // camera); the vertex gloss channel (or material roughness) sets tightness
    // and strength.
    float gloss = clamp(v_color0.a * u_meshColor.a, 0.0, 1.0);
    vec3 view = vec3(0.0, 0.0, 1.0);
    vec3 halfVec = normalize(l + view);
    float ndh = max(dot(n, halfVec), 0.0);
    float spec = pow(ndh, mix(8.0, 56.0, gloss)) * gloss * u_meshParams2.w * step(0.001, ndl);
    color += vec3(0.86, 0.94, 1.0) * spec;

    // Rim / fresnel edge: the silhouette picks up the rim colour so the mesh
    // reads as a neon-lit hull against the dark background.
    float rim = pow(1.0 - clamp(n.z, 0.0, 1.0), 3.0) * u_meshParams.w;
    color += u_meshParams.rgb * rim * (0.35 + 0.65 * light);

    color += glow;

    gl_FragColor = vec4(color, u_meshMaterial.x);
}
