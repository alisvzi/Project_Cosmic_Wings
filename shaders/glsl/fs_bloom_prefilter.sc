$input v_texcoord0

#include <bgfx_shader.sh>

// Bloom prefilter: downsamples the scene target 2x2 and keeps only pixels
// brighter than the threshold (soft knee), producing the first bloom level
// at half the scene resolution.
SAMPLER2D(s_sceneColor, 0);

// x = brightness threshold, y = knee width (soft threshold),
// z = 1 / sceneWidth, w = 1 / sceneHeight
uniform vec4 u_bloomParams;

void main()
{
    vec2 t = u_bloomParams.zw;
    vec2 uv = v_texcoord0;
    vec3 color = texture2D(s_sceneColor, uv + vec2(-0.5, -0.5) * t).rgb
               + texture2D(s_sceneColor, uv + vec2( 0.5, -0.5) * t).rgb
               + texture2D(s_sceneColor, uv + vec2(-0.5,  0.5) * t).rgb
               + texture2D(s_sceneColor, uv + vec2( 0.5,  0.5) * t).rgb;
    color *= 0.25;

    float brightness = max(color.r, max(color.g, color.b));
    float knee = max(u_bloomParams.y, 0.0001);
    float soft = clamp(brightness - u_bloomParams.x + knee, 0.0, 2.0 * knee);
    soft = soft * soft / (4.0 * knee);
    float contribution = max(soft, brightness - u_bloomParams.x) / max(brightness, 0.0001);
    gl_FragColor = vec4(color * contribution, 1.0);
}
