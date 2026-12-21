$input v_texcoord0

#include <bgfx_shader.sh>

// Bloom upsample-combine: takes the next-smaller bloom level, filters it with
// a 3x3 tent kernel so the glow spreads smoothly, and adds the current level's
// downsample target (both in HDR when the scene target is RGBA16F).
// One pass per level, from the smallest pair up to level 0.
SAMPLER2D(s_bloomSource, 0);  // smaller level to upsample
SAMPLER2D(s_bloomHigh, 1);    // current (larger) level downsample target

// xy = 1 / sourceWidth, 1 / sourceHeight
// z  = weight of the upsampled smaller level
// w  = weight of the current level's downsample target
uniform vec4 u_bloomParams;

void main()
{
    vec2 t = u_bloomParams.xy;
    vec2 uv = v_texcoord0;

    vec3 low = texture2D(s_bloomSource, uv).rgb * 4.0;
    low += (texture2D(s_bloomSource, uv + vec2(-t.x, 0.0)).rgb
          + texture2D(s_bloomSource, uv + vec2( t.x, 0.0)).rgb
          + texture2D(s_bloomSource, uv + vec2(0.0, -t.y)).rgb
          + texture2D(s_bloomSource, uv + vec2(0.0,  t.y)).rgb) * 2.0;
    low += texture2D(s_bloomSource, uv + vec2(-t.x, -t.y)).rgb
         + texture2D(s_bloomSource, uv + vec2( t.x, -t.y)).rgb
         + texture2D(s_bloomSource, uv + vec2(-t.x,  t.y)).rgb
         + texture2D(s_bloomSource, uv + vec2( t.x,  t.y)).rgb;
    low *= 0.0625;  // / 16

    vec3 high = texture2D(s_bloomHigh, uv).rgb;
    vec3 color = low * u_bloomParams.z + high * u_bloomParams.w;
    gl_FragColor = vec4(color, 1.0);
}
