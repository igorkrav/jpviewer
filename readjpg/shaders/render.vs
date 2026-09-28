    #version 330 core
    layout (location = 0) in vec2 aPos;
    layout (location = 1) in vec2 aTexCoord;
    out vec2 TexCoord;
    void main() {
        gl_Position = vec4(aPos, 0.0, 1.0);
        // Flip Y texture coordinate because OpenGL expects image origin at bottom-left
        TexCoord = vec2(aTexCoord.x, 1.0 - aTexCoord.y); 
    }
