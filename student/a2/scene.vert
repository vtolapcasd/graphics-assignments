#version 450 core

layout(location=0) in vec2 aPosition;
layout(location=1) in vec3 aColor;

uniform mat3 uModel;

out vec3 vColor;

void main()
{
    // TODO A2.6: apply model transform to homogeneous local position.
    // Hint: Use GLSL vec3(aPosition, 1.0) and mat3 * vec3. A final component of 0 would discard translation.
    //gl_Position=vec4(aPosition,0,1);
    //vColor=aColor;

    // 2D 위치를 동차 좌표로 변환
    vec3 transformedPosition = uModel * vec3(aPosition, 1.0);

    // 변환된 위치를 화면 좌표로 전달
    gl_Position = vec4(transformedPosition.xy, 0.0, 1.0);

    vColor = aColor;

}
