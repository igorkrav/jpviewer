#include <iostream>
#include <fstream>
#include <vector>
#include <string>

// GLAD must always be included BEFORE GLFW
#include <GL/glew.h>
//#include <glad/glad.h>
#include <GLFW/glfw3.h>

// GLM Headers for Matrix Transformations
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

// Include stb_truetype header
#include "stb_truetype.h"
//#include <.gitignore>


class FontRenderer {
private:
    unsigned int VAO, VBO;
    unsigned int shaderProgram;
    unsigned int atlasTexture;
    stbtt_bakedchar baked_chars[96]; // Buffer tracking printable ASCII chars 32..126
    const int atlasWidth = 512;
    const int atlasHeight = 512;
    std::string fontPath;
    float fontSize;
    float fontAscent; // Internal metrics pixel offset for top-alignment

    void compileShaders();

public:
    FontRenderer(const std::string& fontPath, float size);
    FontRenderer(const std::string& fontPath, int size);

    bool init();

    ~FontRenderer() {
        glDeleteVertexArrays(1, &VAO);
        glDeleteBuffers(1, &VBO);
        glDeleteTextures(1, &atlasTexture);
        glDeleteProgram(shaderProgram);
    }

    void setFontSize(float size) {
        fontSize = size;
        init(); // Reinitialize the font renderer with the new size
    }

    // Assigns an Orthographic matrix updating global projection logic
    void SetProjection(int windowWidth, int windowHeight) {
        glUseProgram(shaderProgram);
        // Setting bounds: Top-Left is (0,0), Bottom-Right is (width, height)
        glm::mat4 projection = glm::ortho(0.0f, static_cast<float>(windowWidth), static_cast<float>(windowHeight), 0.0f, -1.0f, 1.0f);
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
    }

    // Draws raw string parameters using crisp pixel-aligned coordinates
    void DrawText(const std::string& text, float x, float y, glm::vec3 color) const;
    //void DrawText(float x, float y, glm::vec3 color,
    //    char* format, int count, ...) const;
    void DrawText(float x, float y, glm::vec3 color,
        const char* format, ...) const;
    glm::vec2 GetTextSize(const std::string& text);
    float GetTextWidth(const std::string& text);
    float GetTextHeight();
};
