#pragma once

#include "camera.hpp"

struct Texture
{
    GLuint id = 0;
    int width = 0, height = 0;

    Texture() = default;
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    ~Texture() { glDeleteTextures(1, &id); }
};

inline void createTexture(Texture& texture, const Image& image)
{
    texture.width = image.width;
    texture.height = image.height;

    // TODO A4.1: DSA create, allocate one mip level (RGB8), upload RGB/UNSIGNED_BYTE pixels.
    // Hint: Use target=GL_TEXTURE_2D, internalformat=GL_RGB8, format=GL_RGB, and type=GL_UNSIGNED_BYTE. 
    // Set RGB row alignment with glPixelStorei(GL_UNPACK_ALIGNMENT, ...) and restore the previous state.

    // 1. DSA 텍스처 생성 (GL_TEXTURE_2D)
    glCreateTextures(GL_TEXTURE_2D, 1, &texture.id);

    // 2. 픽셀 언팩 정렬(Alignment) 설정 및 복원 준비 (RGB 3바이트 데이터 안전 업로드)
    GLint prevAlignment = 4;
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &prevAlignment);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    // 3. 텍스처 스토리지 할당 (1개 밉 레벨, GL_RGB8)
    glTextureStorage2D(texture.id, 1, GL_RGB8, texture.width, texture.height);

    // 4. image.rgb (std::vector<unsigned char>) 에서 데이터 포인터 가져오기
    const void* pixelPtr = image.rgb.data();

    glTextureSubImage2D(
        texture.id,
        0,              // 밉 레벨 0
        0, 0,           // xoffset, yoffset
        texture.width,
        texture.height,
        GL_RGB,
        GL_UNSIGNED_BYTE,
        pixelPtr
    );

    // 5. 이전 언팩 정렬 상태 복원
    glPixelStorei(GL_UNPACK_ALIGNMENT, prevAlignment);
}

inline void textureSettings(const Texture& texture, bool linear, bool repeat)
{
    if (!texture.id) return;

    // TODO A4.2: set min/mag filters and S/T wrap with glTextureParameteri.
    // Hint: Set GL_TEXTURE_MIN_FILTER/MAG_FILTER to GL_NEAREST or GL_LINEAR, and GL_TEXTURE_WRAP_S/T to GL_REPEAT or GL_CLAMP_TO_EDGE.

    GLint filter = linear ? GL_LINEAR : GL_NEAREST;
    GLint wrap = repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE;

    glTextureParameteri(texture.id, GL_TEXTURE_MIN_FILTER, filter);
    glTextureParameteri(texture.id, GL_TEXTURE_MAG_FILTER, filter);
    glTextureParameteri(texture.id, GL_TEXTURE_WRAP_S, wrap);
    glTextureParameteri(texture.id, GL_TEXTURE_WRAP_T, wrap);
}

inline void createTexturedQuad(Mesh& mesh)
{
    // TODO A4.3: four white vertices with position and UV, six indices; use A1 createMesh.
    // Hint: Use std::vector<Vertex>, std::vector<unsigned>, and createMesh. Vertex field order is x,y,r,g,b,u,v.
    // Bottom vertices have v=1, top vertices v=0 to match the provided PNG loader.

    std::vector<Vertex> vertices = {
        // x,      y,    r,    g,    b,    u,    v
        { -0.5f,  0.5f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f }, // Top-Left (0)
        {  0.5f,  0.5f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f }, // Top-Right (1)
        { -0.5f, -0.5f, 1.0f, 1.0f, 1.0f, 0.0f, 1.0f }, // Bottom-Left (2)
        {  0.5f, -0.5f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f }  // Bottom-Right (3)
    };

    std::vector<unsigned> indices = {
        0, 2, 1,
        1, 2, 3
    };

    createMesh(mesh, vertices, indices);

    if (!mesh.vao) return;

    // TODO A4.4: connect UV attribute location 2 (two floats) to VBO binding 0.
    // Hint: Use glVertexArrayAttribFormat, glVertexArrayAttribBinding, glEnableVertexArrayAttrib, and offsetof(Vertex, u).

    glVertexArrayAttribFormat(mesh.vao, 2, 2, GL_FLOAT, GL_FALSE, offsetof(Vertex, u));
    glVertexArrayAttribBinding(mesh.vao, 2, 0);
    glEnableVertexArrayAttrib(mesh.vao, 2);
}

struct UvRect
{
    Vec2 offset{ 0, 0 };
    Vec2 scale{ 1, 1 };
};

inline UvRect insetTile(UvRect uv, int width, int height)
{
    uv.offset.x += .5f / width;
    uv.offset.y += .5f / height;
    uv.scale.x -= 1.0f / width;
    uv.scale.y -= 1.0f / height;
    return uv;
}

inline UvRect atlasRect(int tile, int columns, int rows, int width, int height)
{
    // TODO A4.5: tile number -> row/column -> UV offset and scale.
    // Hint: Use integer / and % to find the row/column, and floating-point division for UV calculations. Finish with insetTile.

    if (columns <= 0 || rows <= 0) return {};

    int col = tile % columns;
    int row = tile / columns;

    UvRect uv;
    uv.scale.x = 1.0f / static_cast<float>(columns);
    uv.scale.y = 1.0f / static_cast<float>(rows);
    uv.offset.x = static_cast<float>(col) * uv.scale.x;
    uv.offset.y = static_cast<float>(row) * uv.scale.y;

    return insetTile(uv, width, height);
}

struct Sprite
{
    Object object;
    const Texture* texture = nullptr;
    int tile = 0;
};

inline void drawSprite(const Sprite& sprite, GLuint program, UvRect uv)
{
    if (!sprite.texture || !sprite.texture->id) return;

    // TODO A4.6: bind texture to unit 0, connect sampler, upload textured mode and UV rect.
    // Hint: Use glBindTextureUnit, glGetUniformLocation, glProgramUniform1i (sampler and bool), and glProgramUniform2f (UV).

    glBindTextureUnit(0, sprite.texture->id);

    GLint uSamplerLoc = glGetUniformLocation(program, "uSampler");
    GLint uTexturedLoc = glGetUniformLocation(program, "uTextured");
    GLint uUvOffsetLoc = glGetUniformLocation(program, "uUvOffset");
    GLint uUvScaleLoc = glGetUniformLocation(program, "uUvScale");

    if (uSamplerLoc != -1)
    {
        glProgramUniform1i(program, uSamplerLoc, 0);
    }
    if (uTexturedLoc != -1)
    {
        glProgramUniform1i(program, uTexturedLoc, 1);
    }
    if (uUvOffsetLoc != -1)
    {
        glProgramUniform2f(program, uUvOffsetLoc, uv.offset.x, uv.offset.y);
    }
    if (uUvScaleLoc != -1)
    {
        glProgramUniform2f(program, uUvScaleLoc, uv.scale.x, uv.scale.y);
    }

    drawObject(sprite.object, program);
}