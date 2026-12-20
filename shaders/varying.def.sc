// Shared vertex input and varying declarations for all Cosmic Wings shaders.
// Compiled by bgfx shaderc through --varyingdef.

vec3 a_position  : POSITION;
vec2 a_texcoord0 : TEXCOORD0;
vec4 a_color0    : COLOR0;
vec3 a_normal    : NORMAL;

vec2 v_texcoord0 : TEXCOORD0 = vec2(0.0, 0.0);
vec4 v_color0    : COLOR0    = vec4(1.0, 1.0, 1.0, 1.0);
vec3 v_normal    : TEXCOORD1 = vec3(0.0, 0.0, 1.0);
