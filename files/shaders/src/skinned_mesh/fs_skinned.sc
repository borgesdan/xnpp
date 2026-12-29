$input v_normal, v_texcoord0

#include "../bgfx_shader.sh"

SAMPLER2D(s_texColor, 0);

uniform vec4 u_diffuseColor;  // rgb = cor difusa, a = alpha
uniform vec4 u_emissiveColor; // rgb = emissive
uniform vec4 u_ambientColor;  // rgb = ambient
uniform vec4 u_lightDir;      // xyz = direção da luz principal (normalizada)
uniform vec4 u_lightColor;    // rgb = cor da luz principal
uniform vec4 u_flags;         // x = textureEnabled (0.0 ou 1.0)

void main()
{
    vec4 texColor = vec4_splat(1.0);
    if (u_flags.x > 0.5)
    {
        texColor = texture2D(s_texColor, v_texcoord0);
    }

    vec3 N = normalize(v_normal);
    vec3 L = normalize(-u_lightDir.xyz);
    float ndl = max(dot(N, L), 0.0);

    vec3 lighting = u_ambientColor.rgb + (u_lightColor.rgb * ndl);
    vec3 color = (texColor.rgb * u_diffuseColor.rgb * lighting) + u_emissiveColor.rgb;

    gl_FragColor = vec4(color, texColor.a * u_diffuseColor.a);
}