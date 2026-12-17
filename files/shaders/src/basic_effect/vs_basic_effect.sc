$input a_position, a_normal, a_color0, a_texcoord0
$output v_color0, v_texcoord0, v_worldPos, v_normal, v_fogFactor

#include "../bgfx_shader.sh"

uniform mat4 u_worldViewProj;
uniform mat4 u_world;
uniform mat4 u_worldInverseTranspose;
uniform vec4 u_shaderFlags; // x: Texture, y: VertexColor, z: Lighting, w: Fog
uniform vec4 u_fogVector;

void main()
{
    vec4 pos = vec4(a_position, 1.0);
    gl_Position = mul(u_worldViewProj, pos);

    v_worldPos = mul(u_world, pos).xyz;
    v_normal   = normalize(mul(u_worldInverseTranspose, vec4(a_normal, 0.0)).xyz);
    v_texcoord0 = a_texcoord0;

    // Se VertexColorEnabled == 0, força branco neutro para não escurecer o material
    v_color0 = mix(vec4(1.0, 1.0, 1.0, 1.0), a_color0, u_shaderFlags.y);

    // Fator de neblina idêntico ao XNA BasicEffect (saturate(dot(pos, u_fogVector)))
    v_fogFactor = clamp(dot(pos, u_fogVector), 0.0, 1.0) * u_shaderFlags.w;
}