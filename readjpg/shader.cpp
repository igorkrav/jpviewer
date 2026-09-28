/*
 * Copyright(C) 2026 Igor Kravchenko <igorkrav@gmail.com>
 * 
 * Licensed under the MIT License. 
 * See the LICENSE file in the project root for full license information.
 */

#include <GL/glew.h>
#include <stdlib.h>
#include <memory.h>
#include "Common.h"

#include "shader.h"

const char* shader::vertexShaderSource = R"(
    #version 330 core
    layout (location = 0) in vec2 aPos;
    layout (location = 1) in vec2 aTexCoord;
    out vec2 TexCoord;
    void main() {
        gl_Position = vec4(aPos, 0.0, 1.0);
        // Flip Y texture coordinate because OpenGL expects image origin at bottom-left
        TexCoord = vec2(aTexCoord.x, 1.0 - aTexCoord.y); 
    }
)";

const char* shader::fragmentShaderSource = R"(
    #version 330 core
    out vec4 FragColor;
    in vec2 TexCoord;
    uniform sampler2D texture1;
    void main() {
        FragColor = texture(texture1, TexCoord);
    }
)";

shader::shader(int vsResId, int fsResId)
: shaderProgram(-1)
{
    load(vsResId, VXshader);
    load(fsResId, FXshader);
}

bool shader::load(int resId, ShaderType shtype)
{
    bool res = false;
    HMODULE hModule = GetModuleHandle(NULL);
    HRSRC hRes = FindResource(hModule, MAKEINTRESOURCE(resId), L"SHADER");
    if (!hRes)
        return res;
    DWORD dwSize = SizeofResource(hModule, hRes);
    if (!dwSize)
        return res;
    HGLOBAL hGlob = LoadResource(hModule, hRes);
    if (!hGlob)
        return res;

    const BYTE* pData = reinterpret_cast<const BYTE*>(::LockResource(hGlob));

    GLchar* shaderText = new GLchar[dwSize + 1];

    shaderText[dwSize] = 0;
    memcpy(shaderText, pData, dwSize);

    switch (shtype) {
    case FXshader:
        fShaderSrc = shaderText;
        res = true;
        break;
    case VXshader:
        vShaderSrc = shaderText;
        res = true;
        break;
    default:
        delete[] shaderText;
        res = false;
    }

    UnlockResource(hGlob);
    FreeResource(hRes);

    return res;
}

shader::~shader()
{
    delete[] vShaderSrc;
    delete[] fShaderSrc;
    if (shaderProgram != -1) {
        glDeleteProgram(shaderProgram);
    }
}

bool shader::compileShader()
{
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, vertex(), NULL);
    glCompileShader(vertexShader);

    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, fragment(), NULL);
    glCompileShader(fragmentShader);

    shaderProgram = glCreateProgram();

    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);

    glLinkProgram(shaderProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return (shaderProgram != -1);
}
