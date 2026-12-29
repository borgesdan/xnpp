$input a_position, a_normal, a_texcoord0, a_indices, a_weight
$output v_normal, v_texcoord0

#include "../bgfx_shader.sh"

// 72 ossos = limite padrão do SkinnedEffect.MaxBones no XNA 4.0
uniform mat4 u_bones[72];

void main()
{
    int i0 = int(a_indices.x);
    int i1 = int(a_indices.y);
    int i2 = int(a_indices.z);
    int i3 = int(a_indices.w);

    mat4 skinMatrix =
        u_bones[i0] * a_weight.x +
        u_bones[i1] * a_weight.y +
        u_bones[i2] * a_weight.z +
        u_bones[i3] * a_weight.w;

    vec4 skinnedPos = mul(skinMatrix, vec4(a_position, 1.0));
    gl_Position = mul(u_modelViewProj, skinnedPos);

    vec3 skinnedNormal = mul(skinMatrix, vec4(a_normal, 0.0)).xyz;
    v_normal = normalize(mul(u_model[0], vec4(skinnedNormal, 0.0)).xyz);

    v_texcoord0 = a_texcoord0;
}