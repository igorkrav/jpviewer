/*
 * Copyright(C) 2026 Igor Kravchenko <igorkrav@gmail.com>
 * 
 * Licensed under the MIT License. 
 * See the LICENSE file in the project root for full license information.
 */

#include <GL/glew.h>
#include <stdlib.h>
#include <string.h>
#include <memory.h>
#include "Common.h"

#include "shader.h"
#include <iostream>
#include <vector>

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

shader::shader(const char* vshader, const char* fshader)
: shaderProgram(-1)
{
    vShaderSrc = vshader;

    //std::cout << "fragment build\n";
    //std::cout << "len: " << vShaderSrc.length() << "\n";
    //std::cout << "-----\n" << vShaderSrc.c_str() << "\n";
    //std::cout << "-----\n";
    //std::cout << "Def.shader len: " << strlen(fragmentShaderSource) << "\n";
    //std::cout << fragmentShaderSource << "\n";
    //std::cout << "****************\n";
    //fShaderSrc = fshader;
    //std::cout << "vertex build\n";
    //std::cout << "len: " << fShaderSrc.length() << "\n";
    //std::cout << "len: " << fShaderSrc.c_str() << "\n";
    //std::cout << "Def.shader len: " << strlen(vertexShaderSource) << "\n";
    //std::cout << vertexShaderSource << "\n";
}

bool shader::load(int resId, ShaderType shtype)
{
    bool res = false;

    // Load resources for Windows
#ifdef _MSC_VER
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
#endif
    return res;
}

shader::~shader()
{
    if (shaderProgram != -1) {
        glDeleteProgram(shaderProgram);
    }
}

bool check_error(GLuint shader)
{
    GLint success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (success == GL_FALSE) {
        GLint logLength = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);

        // Allocate a buffer for the message
        std::vector<char> infoLog(logLength);
        glGetShaderInfoLog(shader, logLength, &logLength, &infoLog[0]);

        // Print or handle the error
        std::fprintf(stderr, "Shader compilation failed:\n%s\n", &infoLog[0]);

        //glDeleteShader(shader); // Clean up
        return false;
    }
    return true;
}

bool shader::compileShader()
{
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    const char* vsp = vertex();
    // std::cout << "building vertex\n";
    // std::cout << vsp << "\n";
    glShaderSource(vertexShader, 1, &vsp, NULL);
    glCompileShader(vertexShader);
    if (!check_error(vertexShader)) {
        return false;
    }

    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    const char* fsp = fragment();
    // std::cout << "building fragment\n";
    // std::cout << fsp << "\n";

    glShaderSource(fragmentShader, 1, &fsp, NULL);
    glCompileShader(fragmentShader);
    if (!check_error(fragmentShader)) {
        glDeleteShader(vertexShader);
        return false;
    }

    shaderProgram = glCreateProgram();

    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);

    glLinkProgram(shaderProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return (shaderProgram != -1);
}

void shader::SetValuef(const char* name, GLfloat val)
{
    GLint uniformLoc;
    uniformLoc = glGetUniformLocation(shaderProgram, name);

    if (uniformLoc != -1)
    {
        glUniform1f(uniformLoc, val);
    }
}

void shader::SetValuei(const char* name, int val)
{
    GLint uniformLoc;
    uniformLoc = glGetUniformLocation(shaderProgram, name);

    if (uniformLoc != -1)
    {
        glUniform1i(uniformLoc, val);
    }
}

void shader::SetMatrix2fv(const char* name, const GLfloat* val)
{
    GLint transformLoc = glGetUniformLocation(shaderProgram, name);
    glUniformMatrix2fv(transformLoc, 1, GL_FALSE, val);
}
