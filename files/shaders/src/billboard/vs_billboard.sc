$input a_position, a_normal, a_texcoord0, a_texcoord1
$output v_texcoord0, v_color0

#include "../bgfx_shader.sh"

uniform mat4 u_billboardView;
uniform mat4 u_billboardProj;
uniform vec4 u_eyePosition;    // xyz: posição da câmera no mundo
uniform vec4 u_billboardParams;// x: BillboardWidth, y: BillboardHeight, z: WindAmount
uniform vec4 u_windParams;     // x: WindTime, y: WindWaveSize, z: WindRandomness, w: WindSpeed
uniform vec4 u_windDirection;  // xyz: direção do vento (normalizada)
uniform vec4 u_lightDirection; // xyz: direção da luz (apontando da luz para a superfície)

void main()
{
    float width      = u_billboardParams.x;
    float height     = u_billboardParams.y;
    float windAmount = u_billboardParams.z;

    float windTime       = u_windParams.x;
    float windWaveSize   = u_windParams.y;
    float windRandomness = u_windParams.z;
    float windSpeed      = u_windParams.w;

    float scaleVariation = 1.0 + a_texcoord1 * 0.25;
    width  *= scaleVariation;
    height *= scaleVariation;

    vec3 upVector = normalize(a_normal);
    vec3 eyeVector = a_position - u_eyePosition.xyz;
    vec3 sideVector = normalize(cross(eyeVector, upVector));

    float sideOffset = (a_texcoord0.x - 0.5) * width;
    float upOffset   = (1.0 - a_texcoord0.y) * height;

    vec3 position = a_position + sideVector * sideOffset + upVector * upOffset;

    float wavePhase = (position.x + position.z) * windWaveSize + a_texcoord1 * windRandomness;
    float sway = sin(windTime * windSpeed + wavePhase) * windAmount * (1.0 - a_texcoord0.y);
    position += u_windDirection.xyz * sway;

    vec4 viewPos = mul(u_billboardView, vec4(position, 1.0));
    gl_Position = mul(u_billboardProj, viewPos);

    v_texcoord0 = a_texcoord0;

    float ndotl = max(dot(upVector, -normalize(u_lightDirection.xyz)), 0.0);
    float light = 0.4 + 0.6 * ndotl;
    v_color0 = vec3(light, light, light);
}