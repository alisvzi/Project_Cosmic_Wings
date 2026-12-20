$input a_position, a_texcoord0, a_color0
$output v_texcoord0, v_color0

#include <bgfx_shader.sh>

// x: 1.0 when the backend needs the texture V axis flipped
// (bgfx::Caps::originBottomLeft); 0.0 otherwise.
uniform vec4 u_spriteParams;

void main()
{
    gl_Position = mul(u_viewProj, vec4(a_position, 1.0));
    vec2 uv = a_texcoord0;
    uv.y = uv.y * (1.0 - 2.0 * u_spriteParams.x) + u_spriteParams.x;
    v_texcoord0 = uv;
    v_color0 = a_color0;
}
