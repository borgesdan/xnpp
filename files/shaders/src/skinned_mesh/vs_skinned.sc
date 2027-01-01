$input a_position, a_normal, a_texcoord0, a_indices, a_weight
$output v_normal, v_texcoord0, v_worldPos, v_fogFactor

#include "../bgfx_shader.sh"

uniform mat4 u_worldViewProj;
uniform mat4 u_world;
// 72 ossos = limite padrão do SkinnedEffect.MaxBones no XNA 4.0
uniform mat4 u_bones[72];
uniform vec4 u_fogVector;

void main()
{
    int i0 = clamp(int(a_indices.x * 255.0 + 0.5), 0, 71);
    int i1 = clamp(int(a_indices.y * 255.0 + 0.5), 0, 71);
    int i2 = clamp(int(a_indices.z * 255.0 + 0.5), 0, 71);
    int i3 = clamp(int(a_indices.w * 255.0 + 0.5), 0, 71);

    mat4 skinMatrix =
        u_bones[i0] * a_weight.x +
        u_bones[i1] * a_weight.y +
        u_bones[i2] * a_weight.z +
        u_bones[i3] * a_weight.w;

    vec4 skinnedPos = mul(skinMatrix, vec4(a_position, 1.0));
    gl_Position = mul(u_worldViewProj, skinnedPos);

    vec4 worldPos = mul(u_world, skinnedPos);
    v_worldPos = worldPos.xyz;

    vec3 skinnedNormal = mul(skinMatrix, vec4(a_normal, 0.0)).xyz;
    v_normal = normalize(mul(u_world, vec4(skinnedNormal, 0.0)).xyz);

    v_texcoord0 = a_texcoord0;

    // 0.0 em FogStart, 1.0 em FogEnd (0.0 quando fog desativado)
    v_fogFactor = clamp(dot(skinnedPos, u_fogVector), 0.0, 1.0);
}