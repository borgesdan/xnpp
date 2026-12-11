$input v_color0, v_texcoord0, v_worldPos, v_normal, v_fogFactor

#include "../bgfx_shader.sh"

uniform vec4 u_diffuseColor;  // rgb: diffuse * alpha, a: alpha
uniform vec4 u_emissiveColor; // rgb: (emissive + ambient * diffuse) * alpha
uniform vec4 u_specularColor; // rgb: specular, a: specularPower
uniform vec4 u_eyePosition;
uniform vec4 u_shaderFlags;   // x: Texture, y: VertexColor, z: Lighting, w: Fog

uniform vec4 u_dirLight0Direction;
uniform vec4 u_dirLight0DiffuseColor;
uniform vec4 u_dirLight0SpecularColor;

uniform vec4 u_dirLight1Direction;
uniform vec4 u_dirLight1DiffuseColor;
uniform vec4 u_dirLight1SpecularColor;

uniform vec4 u_dirLight2Direction;
uniform vec4 u_dirLight2DiffuseColor;
uniform vec4 u_dirLight2SpecularColor;

uniform vec4 u_fogColor;

SAMPLER2D(s_texture, 0);

void AccumulateDirectionalLight(
    vec3 normal,
    vec3 viewDir,
    vec3 lightDir,
    vec3 lightDiffuse,
    vec3 lightSpecular,
    float specPower,
    inout vec3 totalDiffuse,
    inout vec3 totalSpecular)
{
    // No XNA, Direction aponta da luz para a superfície; invertemos para calcular N dot L
    vec3 L = -lightDir;
    float ndotl = max(dot(normal, L), 0.0);

    totalDiffuse += lightDiffuse * ndotl;

    if (ndotl > 0.0)
    {
        vec3 halfVec = normalize(L + viewDir);
        float ndoth = max(dot(normal, halfVec), 0.0);
        float specFactor = pow(ndoth, max(specPower, 1.0));
        totalSpecular += lightSpecular * specFactor;
    }
}

void main()
{
    vec4 color = u_diffuseColor * v_color0;

    if (u_shaderFlags.x > 0.5)
    {
        color *= texture2D(s_texture, v_texcoord0);
    }

    // Iluminação direcional (3 luzes padrão do XNA)
    if (u_shaderFlags.z > 0.5)
    {
        vec3 normal  = normalize(v_normal);
        vec3 viewDir = normalize(u_eyePosition.xyz - v_worldPos);

        vec3 totalDiffuse  = vec3(0.0, 0.0, 0.0);
        vec3 totalSpecular = vec3(0.0, 0.0, 0.0);

        AccumulateDirectionalLight(normal, viewDir, u_dirLight0Direction.xyz, u_dirLight0DiffuseColor.xyz, u_dirLight0SpecularColor.xyz, u_specularColor.w, totalDiffuse, totalSpecular);
        AccumulateDirectionalLight(normal, viewDir, u_dirLight1Direction.xyz, u_dirLight1DiffuseColor.xyz, u_dirLight1SpecularColor.xyz, u_specularColor.w, totalDiffuse, totalSpecular);
        AccumulateDirectionalLight(normal, viewDir, u_dirLight2Direction.xyz, u_dirLight2DiffuseColor.xyz, u_dirLight2SpecularColor.xyz, u_specularColor.w, totalDiffuse, totalSpecular);

        // Combina difusa acumulada + emissive/ambient pré-multiplicados + especular
        color.rgb = color.rgb * totalDiffuse + u_emissiveColor.rgb + (totalSpecular * u_specularColor.rgb * color.a);
    }

    // Mistura de neblina (preservando alpha pré-multiplicado)
    if (u_shaderFlags.w > 0.5)
    {
        color.rgb = mix(color.rgb, u_fogColor.rgb * color.a, v_fogFactor);
    }

    gl_FragColor = color;
}