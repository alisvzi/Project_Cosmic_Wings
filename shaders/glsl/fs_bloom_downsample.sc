$input v_texcoord0

#include <bgfx_shader.sh>

// Bloom downsample: 13-tap box/tent filter that halves the source resolution
// and smooths it, used for bloom levels 1..4.
SAMPLER2D(s_bloomSource, 0);

// xy = 1 / sourceWidth, 1 / sourceHeight
uniform vec4 u_bloomParams;

void main()
{
    vec2 t = u_bloomParams.xy;
    vec2 uv = v_texcoord0;

    vec3 a = texture2D(s_bloomSource, uv + t * vec2(-2.0, -2.0)).rgb;
    vec3 b = texture2D(s_bloomSource, uv + t * vec2( 0.0, -2.0)).rgb;
    vec3 c = texture2D(s_bloomSource, uv + t * vec2( 2.0, -2.0)).rgb;
    vec3 d = texture2D(s_bloomSource, uv + t * vec2(-2.0,  0.0)).rgb;
    vec3 e = texture2D(s_bloomSource, uv).rgb;
    vec3 f = texture2D(s_bloomSource, uv + t * vec2( 2.0,  0.0)).rgb;
    vec3 g = texture2D(s_bloomSource, uv + t * vec2(-2.0,  2.0)).rgb;
    vec3 h = texture2D(s_bloomSource, uv + t * vec2( 0.0,  2.0)).rgb;
    vec3 i = texture2D(s_bloomSource, uv + t * vec2( 2.0,  2.0)).rgb;
    vec3 j = texture2D(s_bloomSource, uv + t * vec2(-1.0, -1.0)).rgb;
    vec3 k = texture2D(s_bloomSource, uv + t * vec2( 1.0, -1.0)).rgb;
    vec3 l = texture2D(s_bloomSource, uv + t * vec2(-1.0,  1.0)).rgb;
    vec3 m = texture2D(s_bloomSource, uv + t * vec2( 1.0,  1.0)).rgb;

    vec3 color = e * 0.125;
    color += (a + c + g + i) * 0.03125;
    color += (b + d + f + h) * 0.0625;
    color += (j + k + l + m) * 0.125;
    gl_FragColor = vec4(color, 1.0);
}
