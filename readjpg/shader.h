/*
 * Copyright(C) 2026 Igor Kravchenko <igorkrav@gmail.com>
 * 
 * Licensed under the MIT License. 
 * See the LICENSE file in the project root for full license information.
 */

#pragma once
#include <string>
class shader
{
public:
    enum ShaderType {
        VXshader,
        FXshader,
    };
    shader() : shaderProgram(-1) {}
    shader(int vsResId, int fsResId);
    shader(const char* vshader,
           const char* fshader);

    virtual ~shader();

    const char* vertex() {
        if (!vShaderSrc.empty()) {
            return vShaderSrc.data();
        }
        return vertexShaderSource;
    }
    const char* fragment() {
        if (!fShaderSrc.empty())
            return fShaderSrc.data();
        return fragmentShaderSource;
    }

    bool compileShader();
    const unsigned int getShaderProgram() const { return shaderProgram; }

    // parameters
    void SetValuef(const char* name, GLfloat val);
    void SetValuei(const char* name, int val);
    void SetMatrix2fv(const char* name, const GLfloat* val);


protected:
    bool load(int resId, ShaderType sh);

    static const char* vertexShaderSource;
    static const char* fragmentShaderSource;

    std::string vShaderSrc;
    std::string fShaderSrc;
    unsigned int shaderProgram;
};

