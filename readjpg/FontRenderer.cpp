#define STB_TRUETYPE_IMPLEMENTATION
#include "FontRenderer.h"
#include <cstdarg>

// --- Shaders supporting Matrices ---
const char* fontVertexShaderSource = "#version 330 core\n"
"layout (location = 0) in vec4 vertex; // <vec2 pos, vec2 tex>\n"
"out vec2 TexCoords;\n"
"uniform mat4 projection;\n"
"void main()\n"
"{\n"
"   gl_Position = projection * vec4(vertex.xy, 0.0, 1.0);\n"
"   TexCoords = vertex.zw;\n"
"}\0";

const char* fontFragmentShaderSource = "#version 330 core\n"
"in vec2 TexCoords;\n"
"out vec4 color;\n"
"uniform sampler2D textAtlas;\n"
"uniform vec3 textColor;\n"
"void main()\n"
"{\n"
"    float sampled = texture(textAtlas, TexCoords).r;\n"
"    color = vec4(textColor, sampled);\n"
"}\n\0";


FontRenderer::FontRenderer(const std::string& fontPath, int size)
    : fontPath(fontPath)
    , fontSize(static_cast<float>(size))
    , fontAscent(0.0f)
{
    init();
}

FontRenderer::FontRenderer(const std::string& fontPath, float size)
    : fontPath(fontPath)
    , fontSize(size)
    , fontAscent(0.0f)
{
    init();
}


bool FontRenderer::init()
{
    compileShaders();

    // 1. Read the TrueType Font file into memory
    std::ifstream fontFile(fontPath, std::ios::binary | std::ios::ate);
    if (!fontFile.is_open()) {
        std::cerr << "FontRenderer Error: Failed to open font file at: " << fontPath << std::endl;
        return false;
    }
    std::streamsize t_size = fontFile.tellg();
    fontFile.seekg(0, std::ios::beg);
    std::vector<unsigned char> fontBuffer(t_size);
    fontFile.read((char*)fontBuffer.data(), t_size);
    fontFile.close();

    // 2. Initialize font geometry info to calculate standard vertical metrics
    stbtt_fontinfo info;
    if (!stbtt_InitFont(&info, fontBuffer.data(), 0)) {
        std::cerr << "FontRenderer Error: Failed to init font structural info structure." << std::endl;
        return false;
    }

    int ascent, descent, lineGap;
    stbtt_GetFontVMetrics(&info, &ascent, &descent, &lineGap);
    // Translate structural font scaling metrics directly into uniform pixel bounds
    float scale = stbtt_ScaleForPixelHeight(&info, fontSize);
    fontAscent = static_cast<float>(ascent) * scale;

    // 3. Bake target bitmap transparency layers using standard alpha mapping routines
    std::vector<unsigned char> bitmapBuffer(atlasWidth * atlasHeight);
    stbtt_BakeFontBitmap(fontBuffer.data(), 0, fontSize, bitmapBuffer.data(), atlasWidth, atlasHeight, 32, 96, baked_chars);

    // 4. Bind textures onto GPU pipelines using single-channel formats
    glGenTextures(1, &atlasTexture);
    glBindTexture(GL_TEXTURE_2D, atlasTexture);
    // --- ADD THIS LINE TO FIX RECTANGLE ALIGNMENT BLOCKS ---
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // Tell OpenGL texture bytes are packed 1-by-1

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, atlasWidth, atlasHeight, 0, GL_RED, GL_UNSIGNED_BYTE, bitmapBuffer.data());

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // 5. Build dynamic VBO/VAO layouts to feed transformation pipelines
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    // Pre-allocate structural space requirements for 1 dynamic quad (6 vertices, 4 attributes each)
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, NULL, GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    return true;
}

void FontRenderer::compileShaders() {
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &fontVertexShaderSource, NULL);
    glCompileShader(vertexShader);

    // Quick error checking for vertex compilation
    int success;
    char infoLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cerr << "FontRenderer Shader Error: Vertex compilation failed\n" << infoLog << std::endl;
    }

    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fontFragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cerr << "FontRenderer Shader Error: Fragment compilation failed\n" << infoLog << std::endl;
    }

    shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
}

void FontRenderer::DrawText(const std::string& text, float x, float y, glm::vec3 color) const
{
    glUseProgram(shaderProgram);
    glUniform3f(glGetUniformLocation(shaderProgram, "textColor"), color.x, color.y, color.z);

    // Tells the shader sampler to read from texture slot 0 (GL_TEXTURE0)
    glUniform1i(glGetUniformLocation(shaderProgram, "textAtlas"), 0);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, atlasTexture);
    glBindVertexArray(VAO);

    // Offset the baseline so that passing 'y' positions the text relative to its top edge
    y += fontAscent;

    for (char c : text) {
        if (c < 32 || c > 127) continue; // Boundary security fallback

        stbtt_aligned_quad q;
        stbtt_GetBakedQuad(baked_chars, atlasWidth, atlasHeight, c - 32, &x, &y, &q, 1);

        // Corrected UV texture mapping coordinates preventing text from turning upside down
        /*
        float vertices[6][4] = {
            { q.x0, q.y1, q.s0, q.t0 },
            { q.x1, q.y0, q.s1, q.t1 },
            { q.x0, q.y0, q.s0, q.t1 },

            { q.x0, q.y1, q.s0, q.t0 },
            { q.x1, q.y1, q.s1, q.t0 },
            { q.x1, q.y0, q.s1, q.t1 }
        };
        /*/
        // Corrected coordinate mapping with active Alpha Blending
        float vertices[6][4] = {
            { q.x0, q.y0, q.s0, q.t0 }, // Top-Left
            { q.x1, q.y1, q.s1, q.t1 }, // Bottom-Right
            { q.x0, q.y1, q.s0, q.t1 }, // Bottom-Left

            { q.x0, q.y0, q.s0, q.t0 }, // Top-Left
            { q.x1, q.y0, q.s1, q.t0 }, // Top-Right
            { q.x1, q.y1, q.s1, q.t1 }  // Bottom-Right
        };
        // */

                    // Inject the vertex shifts straight down to open pipeline buffers
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        glDrawArrays(GL_TRIANGLES, 0, 6);
    }
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void FontRenderer::DrawText(float x, float y, glm::vec3 color,
    const char* format, ...) const
{
    if (!format) return;

    char text[256];

    std::va_list args;
    va_start(args, format);									// Parses The String For Variables
    std::vsprintf(text, format, args);						// And Converts Symbols To Actual Numbers
    va_end(args);			

    DrawText(std::string(text), x, y, color);
}

// Returns the bounding width and height of a string in pixels
glm::vec2 FontRenderer::GetTextSize(const std::string& text)
{
    float width = 0.0f;
    float max_height = 0.0f;
    float current_x = 0.0f;
    float current_y = 0.0f;

    for (char c : text) {
        if (c < 32 || c > 127) continue;

        stbtt_aligned_quad q;
        // Pass dummy coordinates (current_x, current_y) to simulate rendering
        stbtt_GetBakedQuad(baked_chars, atlasWidth, atlasHeight, c - 32, &current_x, &current_y, &q, 1);

        // Calculate the height of the individual character box and track the tallest one
        float char_height = q.y1 - q.y0;
        if (char_height > max_height) {
            max_height = char_height;
        }
    }

    // After the loop, current_x contains the absolute pixel length of the entire string
    width = current_x;

    // If the string is empty, ensure we don't return junk metrics
    if (text.empty()) {
        return glm::vec2(0.0f, 0.0f);
    }

    return glm::vec2(width, max_height);
}

float FontRenderer::GetTextHeight()
{
    char c = 'H';
    stbtt_aligned_quad q;
    float current_x = 0.0f;
    float current_y = 0.0f;

    // Pass dummy coordinates (current_x, current_y) to simulate rendering
    stbtt_GetBakedQuad(baked_chars, atlasWidth, atlasHeight, c - 32, &current_x, &current_y, &q, 1);

    // Calculate the height of the individual character box and track the tallest one
    float char_height = q.y1 - q.y0;

    return char_height;
}

float FontRenderer::GetTextWidth(const std::string& text)
{
    char c = 'H';
    stbtt_aligned_quad q;
    float current_x = 0.0f;
    float current_y = 0.0f;
    float length = 0.0f;


    // Pass dummy coordinates (current_x, current_y) to simulate rendering
    stbtt_GetBakedQuad(baked_chars, atlasWidth, atlasHeight, c - 32, &current_x, &current_y, &q, 1);

    // Calculate the height of the individual character box and track the tallest one
    float char_width = q.x1 - q.x0;

    return char_width * text.size();
}
