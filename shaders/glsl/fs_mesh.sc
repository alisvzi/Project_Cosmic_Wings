$input v_normal, v_texcoord0, v_color0

#include <bgfx_shader.sh>

SAMPLER2D(s_texColor, 0);

// rgb = material base color multiplier
uniform vec4 u_meshColor;
// xyz = world-space direction towards the light, w = ambient factor
uniform vec4 u_lightDir;

void main()
{
    vec4 base = v_color0 * u_meshColor * texture2D(s_texColor, v_texcoord0);
    vec3 n = normalize(v_normal);
    float ndl = max(dot(n, u_lightDir.xyz), 0.0);
    float light = u_lightDir.w + (1.0 - u_lightDir.w) * ndl;
    gl_FragColor = vec4(base.rgb * light, base.a);
}
