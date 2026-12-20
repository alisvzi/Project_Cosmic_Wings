$input v_texcoord0, v_color0

#include <bgfx_shader.sh>

SAMPLER2D(s_texColor, 0);

void main()
{
    // Premultiplied output so the same shader works with both alpha blending
    // (ONE, INV_SRC_ALPHA) and additive blending (ONE, ONE).
    vec4 color = texture2D(s_texColor, v_texcoord0) * v_color0;
    gl_FragColor = vec4(color.rgb * color.a, color.a);
}
