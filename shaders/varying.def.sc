// Shared vertex input and varying declarations for all Cosmic Wings shaders.
// Compiled by bgfx shaderc through --varyingdef.

vec3 a_position  : POSITION;
vec2 a_texcoord0 : TEXCOORD0;
vec4 a_color0    : COLOR0;
vec3 a_normal    : NORMAL;

// Per-sprite FX attributes carried on every sprite vertex so the sprite
// batch stays one draw call (see fs_sprite.sc for the channel layout).
vec4 a_fxParams0 : TEXCOORD1;
vec4 a_fxParams1 : TEXCOORD2;
vec4 a_fxParams2 : TEXCOORD3;
vec4 a_color1    : COLOR1;

vec2 v_texcoord0 : TEXCOORD0 = vec2(0.0, 0.0);
vec4 v_color0    : COLOR0    = vec4(1.0, 1.0, 1.0, 1.0);
vec3 v_normal    : TEXCOORD1 = vec3(0.0, 0.0, 1.0);
vec4 v_fxParams0 : TEXCOORD2 = vec4(0.0, 1.0, 0.0, 0.0);
vec4 v_fxParams1 : TEXCOORD3 = vec4(0.0, 0.0, 0.0, 0.0);
vec4 v_fxParams2 : TEXCOORD4 = vec4(1.0, 0.0, 0.0, 0.0);
vec4 v_fxColor   : COLOR1    = vec4(0.0, 0.0, 0.0, 0.0);
// Mesh pipeline: COLOR_1 of the glTF vertex (accent weight, lamp blink
// weight, blink phase, pulse weight) - see fs_mesh.sc.
vec4 v_accent    : COLOR2    = vec4(0.0, 0.0, 0.0, 0.0);
