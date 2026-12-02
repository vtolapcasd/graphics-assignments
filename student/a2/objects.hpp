#pragma once

#include "mesh.hpp"

// CPU scene data. Mesh is shared; each Object owns only its transform state.
struct Object
{
    const Mesh* mesh = nullptr;
    Vec2 position{};
    float angle = 0; // radians
    Vec2 size{1, 1};
};

inline Mat3 translation(float x, float y)
{
    // TODO A2.1a: homogeneous 2D translation matrix.
    // Hint: Initialize Mat3 with nine entries in braces, written row by row as on paper.
    ///return Mat3::identity();
    return Mat3{
    1, 0, x,
    0, 1, y,
    0, 0, 1
    };
}

inline Mat3 rotation(float radians)
{
    // TODO A2.1b: counterclockwise 2D rotation matrix.
    // Hint: Use std::cos(radians), std::sin(radians), and a Mat3 initializer. Write entries row by row.
    ///return Mat3::identity();
    float c = std::cos(radians);
    float s = std::sin(radians);

    return Mat3{
        c, -s, 0,
        s,  c, 0,
        0,  0, 1
    };
}

inline Mat3 scaling(float x, float y)
{
    // TODO A2.1c: independent x/y scaling matrix.
    // Hint: Initialize Mat3 with x/y scale factors and the homogeneous coordinate entry. No OpenGL calls are needed here.
    ///return Mat3::identity();
    return Mat3{
    x, 0, 0,
    0, y, 0,
    0, 0, 1
    };
}

inline Mat3 modelMatrix(const Object& o, bool useSRT = false)
{
    // TODO A2.2: TRS normally, SRT when useSRT is true.
    // Hint: Reuse translation, rotation, scaling, and Mat3::operator*. A * B applies B first.
    ///return Mat3::identity();
    Mat3 T = translation(o.position.x, o.position.y);
    Mat3 R = rotation(o.angle);
    Mat3 S = scaling(o.size.x, o.size.y);

    if (useSRT)
        return S * R * T;

    return T * R * S;
}

inline std::vector<Object> makeObjects(const Mesh& mesh)
{
    // TODO A2.3: create three objects sharing mesh, with distinct position/angle/size.
    // Hint: Add Object{mesh pointer, position, angle, size} entries to std::vector<Object>. A2 positions are not measured in pixels.
    ///return {
    ///    {&mesh, {0, 0}, 0, {1, 1}}
    ///}; // Prior assignment's single house.
    return {
        // 왼쪽 집
        {&mesh, {-0.7f, 0.0f}, 0.0f, {0.5f, 0.5f}},

        // 가운데 집
        {&mesh, {0.0f, 0.0f}, 0.5f, {0.7f, 0.7f}},

        // 오른쪽 집
        {&mesh, {0.7f, 0.0f}, 0.0f, {0.5f, 0.5f}}
    };
}

inline void updateObject(Object& o, const App& app)
{
    // TODO A2.4: WASD translation, Q/E rotation, Z/X scale, R resets position/angle/size to (0,0)/0/(1,1); use app.dt.
    // Hint: Use app.down(GLFW_KEY_...) for held keys, app.pressed(...) for a new key press, and app.dt for frame time in seconds.
    // Only modify o; do not recreate the VBO or modify shared mesh vertices.
    float moveSpeed = 0.8f;
    float rotateSpeed = 1.5f;
    float scaleSpeed = 0.5f;

    // WASD 이동
    if (app.down(GLFW_KEY_W))
        o.position.y += moveSpeed * app.dt;

    if (app.down(GLFW_KEY_S))
        o.position.y -= moveSpeed * app.dt;

    if (app.down(GLFW_KEY_A))
        o.position.x -= moveSpeed * app.dt;

    if (app.down(GLFW_KEY_D))
        o.position.x += moveSpeed * app.dt;

    // Q/E 회전
    if (app.down(GLFW_KEY_Q))
        o.angle += rotateSpeed * app.dt;

    if (app.down(GLFW_KEY_E))
        o.angle -= rotateSpeed * app.dt;

    // Z/X 크기 조절
    if (app.down(GLFW_KEY_Z)) {
        o.size.x -= scaleSpeed * app.dt;
        o.size.y -= scaleSpeed * app.dt;
    }

    if (app.down(GLFW_KEY_X)) {
        o.size.x += scaleSpeed * app.dt;
        o.size.y += scaleSpeed * app.dt;
    }

    // R 초기화
    if (app.pressed(GLFW_KEY_R)) {
        o.position = { 0.0f, 0.0f };
        o.angle = 0.0f;
        o.size = { 1.0f, 1.0f };
    }
}

inline void drawObject(const Object& o, GLuint program, bool useSRT = false)
{
    if (!o.mesh) return;

    // TODO A2.5: compute model matrix and upload uModel
    // Hint: Use the GLint returned by glGetUniformLocation(program, "uModel") with glProgramUniformMatrix3fv(program, location, count, transpose, data). Access matrix data with m.data().
    // (column-major, transpose GL_FALSE).
    // glProgramUniformMatrix3fv uploads to the named program.
    Mat3 m = modelMatrix(o, useSRT);

    GLint location = glGetUniformLocation(program, "uModel");

    glProgramUniformMatrix3fv(
        program,
        location,
        1,
        GL_FALSE,
        m.m.data()
    );
    drawMesh(*o.mesh);
}
