$input v_texcoord0

#include <bgfx_shader.sh>

SAMPLER2D(s_farLayer, 0);
SAMPLER2D(s_midLayer, 1);
SAMPLER2D(s_nearLayer, 2);

// x = time in seconds
// y = viewport aspect ratio (width / height)
// z = drift speed scale
// w = unused
uniform vec4 u_parallaxParams;

// Cover-fit the 16:9 layer art to the screen, drift it horizontally at a
// per-layer speed, and mirror-wrap so the composition tiles seamlessly once
// it has scrolled past its edge.
vec2 layerUv(vec2 uv, float drift, float sway)
{
    float screenAspect = u_parallaxParams.y;
    float imageAspect = 16.0 / 9.0;
    vec2 p = uv - 0.5;
    if (screenAspect > imageAspect)
    {
        p.y = p.y * (imageAspect / screenAspect);
    }
    else
    {
        p.x = p.x * (screenAspect / imageAspect);
    }
    p.x = p.x + drift * u_parallaxParams.x * u_parallaxParams.z;
    p.y = p.y + sway * u_parallaxParams.z * 0.5 * sin(u_parallaxParams.x * 0.05);
    vec2 t = p + 0.5;
    return 1.0 - abs(fract(t * 0.5) * 2.0 - 1.0);
}

void main()
{
    vec2 uv = v_texcoord0;

    // Layer 0 (far): opaque deep-space backdrop.
    vec3 col = texture2D(s_farLayer, layerUv(uv, 0.0015, 0.0)).rgb;

    // Layer 1 (mid): gas giant, nebula veils and stars over the backdrop.
    vec4 mid = texture2D(s_midLayer, layerUv(uv, 0.0040, 0.25));
    col = mix(col, mid.rgb, mid.a);

    // Layer 2 (near): star glints, dust motes and asteroid silhouettes.
    vec4 near = texture2D(s_nearLayer, layerUv(uv, 0.0090, 0.6));
    col = mix(col, near.rgb, near.a);

    gl_FragColor = vec4(col, 1.0);
}
