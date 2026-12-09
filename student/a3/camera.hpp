#pragma once

#include "objects.hpp"

struct Camera
{
    Vec2 position{};
    float angle = 0;
    float height = 6;
};

inline Mat3 viewMatrix(const Camera& c)
{
    // TODO A3.1: inverse camera pose; inverse rotation after inverse translation.
    // Hint: Reuse A2 rotation, translation, and Mat3 multiplication to construct the inverse camera transform.
    // 카메라는 월드 상에서 translation(c.position) 후 rotation(c.angle) 됩니다.
    // 카메라의 역변환(뷰 변환)은 역평행이동 후 역회전입니다: V = R(-c.angle) * T(-c.position)
    float cosA = std::cos(-c.angle);
    float sinA = std::sin(-c.angle);
    float tx = -c.position.x;
    float ty = -c.position.y;

    // R(-angle) * T(-position) 합성 행렬 직접 구성 (열 우선/Column-major)
    Mat3 V = Mat3::identity();
    V.m[0] = cosA;  V.m[3] = -sinA; V.m[6] = cosA * tx - sinA * ty;
    V.m[1] = sinA;  V.m[4] = cosA;  V.m[7] = sinA * tx + cosA * ty;
    V.m[2] = 0.0f;  V.m[5] = 0.0f;  V.m[8] = 1.0f;
    return V;
    //return Mat3::identity();
}

inline Mat3 cameraToClipSpace(const Camera& c, float aspect)
{
    // TODO A3.2: map the visible camera rectangle to clip-space xy in [-1, 1] with w = 1.
    // Hint: Reuse A2 scaling. Map each camera half-extent to 1 in NDC.
    // 카메라의 보이는 세로 높이가 c.height 이므로,
    // 세로의 절반 범위(half-height)는 c.height / 2.0f 이고,
    // 가로의 절반 범위(half-width)는 (c.height / 2.0f) * aspect 입니다.
    // NDC [-1, 1]로 매핑하려면 x는 1 / (half_width), y는 1 / (half_height)로 스케일링해야 합니다.
    float halfHeight = c.height * 0.5f;
    float halfWidth = halfHeight * aspect;

    float sx = 1.0f / halfWidth;
    float sy = 1.0f / halfHeight;

    // scaling 행렬 직접 생성 (column-major)
    Mat3 S = Mat3::identity();
    S.m[0] = sx;    S.m[3] = 0.0f;  S.m[6] = 0.0f;
    S.m[1] = 0.0f;  S.m[4] = sy;    S.m[7] = 0.0f;
    S.m[2] = 0.0f;  S.m[5] = 0.0f;  S.m[8] = 1.0f;

    return S;
    //return Mat3::identity();
}

inline void updateCamera(Camera& c, const App& app)
{
    // TODO A3.3: arrows pan, U/J rotate, =/- zoom, C resets; clamp height to [2, 20].
    // Hint: Use app.down, app.pressed, and app.dt. Limit height with std::clamp or std::min/std::max.
    // Pan in world axes. Camera motion does not edit Object positions.
    // 이동 속도, 회전 속도, 줌 속도 설정 (필요에 따라 조절 가능)
    float panSpeed = 5.0f;
    float rotSpeed = 1.5f;
    float zoomSpeed = 4.0f;

    // app.down은 함수 호출 형태 app.down(GLFW_KEY_...) 로 사용
    // app.pressed도 함수 호출 형태 app.pressed(GLFW_KEY_...) 로 사용 (또는 기존 연산자 지원 확인)

    // 1. Arrow keys (Pan in world axes)
    if (app.down(GLFW_KEY_LEFT))  c.position.x -= panSpeed * app.dt;
    if (app.down(GLFW_KEY_RIGHT)) c.position.x += panSpeed * app.dt;
    if (app.down(GLFW_KEY_DOWN))  c.position.y -= panSpeed * app.dt;
    if (app.down(GLFW_KEY_UP))    c.position.y += panSpeed * app.dt;

    // 2. U/J rotate
    if (app.down(GLFW_KEY_U)) c.angle += rotSpeed * app.dt;
    if (app.down(GLFW_KEY_J)) c.angle -= rotSpeed * app.dt;

    // 3. = / - zoom
    if (app.down(GLFW_KEY_EQUAL)) c.height -= zoomSpeed * app.dt;
    if (app.down(GLFW_KEY_MINUS)) c.height += zoomSpeed * app.dt;

    // 4. C resets
    if (app.pressed(GLFW_KEY_C))
    {
        c.position = Vec2{ 0.0f, 0.0f };
        c.angle = 0.0f;
        c.height = 6.0f;
    }

    // 5. Clamp height to [2, 20]
    c.height = std::clamp(c.height, 2.0f, 20.0f);
}

inline std::vector<Object> makeWorld(const Mesh& mesh)
{
    // TODO A3.4: place houses both inside and outside the initial camera view.
    // Hint: Use std::vector<Object> with a shared mesh pointer. Determine the visible region from the initial camera height and aspect ratio.
    // 초기 카메라 설정: position = (0,0), height = 6.
    // 초기 가로세로 비율을 대략 4:3 ~ 16:9라고 가정할 때, 
    // y 범위는 약 [-3, 3], x 범위는 약 [-4, 4] 또는 [-5.3, 5.3] 정도가 시야 내부입니다.
    // 시야 안쪽(inside)과 시야 바깥쪽(outside)에 집(Object)들을 여러 개 배치합니다.

    std::vector<Object> world;
    // Object가 구조체일 때 직접 초기화 리스트로 생성
        // (만약 Vec2가 {x, y} 혹은 Vec2{x, y} 형식을 받는 경우)
        // 구조체 멤버 순서: mesh(or pointer/reference), position, angle, scale

// &mesh 를 전달하여 const Mesh* 포인터 타입으로 일치시킵니다.
    // 1. Inside initial camera view (height = 6, aspect ~ 1.33-1.77)
    world.push_back(Object{ &mesh, Vec2{ 0.0f,  0.0f}, 0.0f, Vec2{1.0f, 1.0f} });
    world.push_back(Object{ &mesh, Vec2{-2.0f,  1.5f}, 0.2f, Vec2{0.8f, 0.8f} });
    world.push_back(Object{ &mesh, Vec2{ 2.2f, -1.0f}, -0.4f, Vec2{1.1f, 1.1f} });
    world.push_back(Object{ &mesh, Vec2{-1.5f, -1.5f}, 0.5f, Vec2{0.9f, 0.9f} });

    // 2. Outside initial camera view (멀리 있는 집들)
    world.push_back(Object{ &mesh, Vec2{-6.0f,  4.0f}, 0.1f, Vec2{1.2f, 1.2f} });
    world.push_back(Object{ &mesh, Vec2{ 6.5f,  3.5f}, -0.3f, Vec2{1.0f, 1.0f} });
    world.push_back(Object{ &mesh, Vec2{-5.5f, -4.5f}, 0.7f, Vec2{0.8f, 0.8f} });
    world.push_back(Object{ &mesh, Vec2{ 7.0f, -5.0f}, -0.6f, Vec2{1.3f, 1.3f} });
    world.push_back(Object{ &mesh, Vec2{ 0.0f,  7.0f}, 1.57f, Vec2{1.0f, 1.0f} });
    world.push_back(Object{ &mesh, Vec2{ 0.0f, -7.0f}, 0.0f, Vec2{1.0f, 1.0f} });

    return world;
    //return makeObjects(mesh);
}

inline void uploadCamera(GLuint program, const Camera& c, int width, int height)
{
    if (width <= 0 || height <= 0) return;

    // TODO A3.5: compute aspect from framebuffer pixels;
    // Hint: Use viewMatrix, cameraToClipSpace, glGetUniformLocation, and glProgramUniformMatrix3fv. Use floating-point division for aspect and GL_FALSE for transpose.
    // upload uView and uCameraToClipSpace.
    // Matrices are column-major.
    // upload uView and uCameraToClipSpace.
    // Matrices are column-major.

    // 1. float 종횡비 계산
    float aspect = static_cast<float>(width) / static_cast<float>(height);

    // 2. 행렬 계산
    Mat3 view = viewMatrix(c);
    Mat3 camToClip = cameraToClipSpace(c, aspect);

    // 3. 유니폼 위치 찾기
    GLint uViewLoc = glGetUniformLocation(program, "uView");
    GLint uCamToClipLoc = glGetUniformLocation(program, "uCameraToClipSpace");

    // 4. 업로드 (3x3 행렬, GL_FALSE는 전치하지 않음을 의미 - column-major 유지)
    if (uViewLoc != -1)
    {
        glProgramUniformMatrix3fv(program, uViewLoc, 1, GL_FALSE, &view.m[0]);
    }
    if (uCamToClipLoc != -1)
    {
        glProgramUniformMatrix3fv(program, uCamToClipLoc, 1, GL_FALSE, &camToClip.m[0]);
    }
}
