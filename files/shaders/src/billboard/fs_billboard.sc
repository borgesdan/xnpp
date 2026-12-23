$input v_texcoord0, v_color0

#include "../bgfx_shader.sh"

uniform vec4 u_alphaTest; // x: threshold (ex: 0.5 para cutout de folhas/grama)

SAMPLER2D(s_texture, 0);

void main()
{
    vec4 color = texture2D(s_texture, v_texcoord0);

    // Alpha test para recortar o fundo transparente sem precisar ordenar por profundidade
    if (u_alphaTest.y > 0.0)
    {
        if (color.a < u_alphaTest.x) discard;
    }
    else
    {
        if (color.a >= u_alphaTest.x || color.a <= 0.01) discard;
    }

    color.rgb *= v_color0;
    gl_FragColor = color;
}