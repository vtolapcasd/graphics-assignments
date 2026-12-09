#version 450 core

in vec3 vColor;
in vec2 vUv;

uniform sampler2D uTexture;
uniform bool uTextured;

out vec4 fragColor;

void main()
{
    // TODO A4.7b: sample texture when uTextured, otherwise keep the colored houses.
    // Hint: Sample with GLSL texture(uTexture, vUv). Select behavior using uTextured and multiply the sampled color by vColor.
    //fragColor = vec4(vColor, 1.0);
    if (uTextured)
    {
        vec4 texColor = texture(uTexture, vUv);
        // 텍스처 색상과 정점 색상(vColor)을 곱해줍니다. (Quad의 색상이 흰색이면 텍스처 원래 색상 유지)
        fragColor = vec4(texColor.rgb * vColor, texColor.a);
    }
    else
    {
        fragColor = vec4(vColor, 1.0);
    }
}
