$input v_normal, v_texcoord0, v_worldPos, v_fogFactor

#include "../bgfx_shader.sh"

SAMPLER2D(s_texColor, 0);

uniform vec4 u_diffuseColor;  // rgb = diffuse * alpha, a = alpha
uniform vec4 u_emissiveColor; // rgb = emissive * alpha
uniform vec4 u_specularColor; // rgb = specularColor, w = specularPower
uniform vec4 u_ambientColor;  // rgb = ambientLightColor
uniform vec4 u_eyePos;        // xyz = posição da câmera em world space
uniform vec4 u_fogColor;      // rgb = cor do fog
uniform vec4 u_flags;         // x = textureEnabled (0.0 ou 1.0), y = weightsPerVertex

uniform vec4 u_lightDir0;
uniform vec4 u_lightDiffuse0;
uniform vec4 u_lightSpecular0;

uniform vec4 u_lightDir1;
uniform vec4 u_lightDiffuse1;
uniform vec4 u_lightSpecular1;

uniform vec4 u_lightDir2;
uniform vec4 u_lightDiffuse2;
uniform vec4 u_lightSpecular2;

void AccumulateLight(
    vec3 N,
    vec3 V,
    vec3 lightDir,
    vec3 lightDiffuse,
    vec3 lightSpecular,
    float specPower,
    inout vec3 diffuseAcc,
    inout vec3 specularAcc)
{
    float dirLenSq = dot(lightDir, lightDir);
    if (dirLenSq < 1e-6)
    {
        return;
    }

    vec3 L = -lightDir * inversesqrt(dirLenSq);
    float ndl = max(dot(N, L), 0.0);

    if (ndl > 0.0)
    {
        diffuseAcc += lightDiffuse * ndl;

        // Blinn-Phong
        vec3 H = normalize(L + V);
        float ndh = max(dot(N, H), 0.0);
        specularAcc += lightSpecular * pow(ndh, specPower);
    }
}

void main()
{
    vec4 texColor = vec4_splat(1.0);
    if (u_flags.x > 0.5)
    {
        texColor = texture2D(s_texColor, v_texcoord0);
    }

    vec3 N = normalize(v_normal);
    vec3 V = normalize(u_eyePos.xyz - v_worldPos);

    vec3 diffuseAcc = u_ambientColor.rgb;
    vec3 specularAcc = vec3_splat(0.0);
    float specPower = max(u_specularColor.w, 1.0);

    AccumulateLight(N, V, u_lightDir0.xyz, u_lightDiffuse0.rgb, u_lightSpecular0.rgb, specPower, diffuseAcc, specularAcc);
    AccumulateLight(N, V, u_lightDir1.xyz, u_lightDiffuse1.rgb, u_lightSpecular1.rgb, specPower, diffuseAcc, specularAcc);
    AccumulateLight(N, V, u_lightDir2.xyz, u_lightDiffuse2.rgb, u_lightSpecular2.rgb, specPower, diffuseAcc, specularAcc);

    // u_diffuseColor.rgb e u_emissiveColor.rgb já vêm pré-multiplicados por u_diffuseColor.a no C++
    float alpha = texColor.a * u_diffuseColor.a;
    vec3 litColor = (texColor.rgb * u_diffuseColor.rgb * diffuseAcc)
                  + u_emissiveColor.rgb
                  + (u_specularColor.rgb * specularAcc);

    // Fog linear em espaço premultiplied alpha
    vec3 finalColor = mix(litColor, u_fogColor.rgb * alpha, v_fogFactor);

    gl_FragColor = vec4(finalColor, alpha);
}