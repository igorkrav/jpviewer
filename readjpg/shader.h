/*
 * Copyright(C) 2026 Igor Kravchenko <igorkrav@gmail.com>
 * 
 * Licensed under the MIT License. 
 * See the LICENSE file in the project root for full license information.
 */

#pragma once
class shader
{
public:
    enum ShaderType {
        VXshader,
        FXshader,
    };
    shader() : shaderProgram(-1) {}
    shader(int vsResId, int fsResId);

    virtual ~shader();

    const char** vertex() {
        if (vShaderSrc)
            return &vShaderSrc;
        return &vertexShaderSource;
    }
    const char** fragment() {
        if (fShaderSrc)
            return &fShaderSrc;
        return &fragmentShaderSource;
    }

    bool compileShader();
    const unsigned int getShaderProgram() const { return shaderProgram; }

protected:
    bool load(int resId, ShaderType sh);

    static const char* vertexShaderSource;
    static const char* fragmentShaderSource;

    const char* vShaderSrc = NULL;
    const char* fShaderSrc = NULL;
    unsigned int shaderProgram;
};

