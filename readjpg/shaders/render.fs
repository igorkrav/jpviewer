#version 330 core
out vec4 FragColor;
in vec2 TexCoord;
// Windowing
uniform float wc;
uniform float ww;
uniform float max_pixel;
uniform bool  inverted;

uniform sampler2D texture1;

float parse(float c)
{
    if (inverted) c = max_pixel - c;
    if (ww == 1.0) return c;
    if (c < wc - ww*0.5) return 0.0;
    if (c == 0.0) return 0.0;
    c = c - (wc - ww*0.5);
    return c/ww;
}

void main() {
    //************
    // just read pixel from texture
    //FragColor = texture(texture1, TexCoord);
    //************

    //vec4 clr = vec4(0.7, 0.8, 0.9, 1.0);

    vec4 clr = texture(texture1, TexCoord);
    //FragColor = clr;
    // for 16bit grayscale
    // float highPrecisionGray = texture(texture1, TexCoords).r;

    //// -----------------
    //// Reads the raw 16-bit integer value (e.g., 32768)
    //int rawGrayValue = texture(rawIntegerTexture, TexCoords).r;

    //// Example: Normalize manually in the shader if needed
    //float normalizedGray = float(rawGrayValue) / 65535.0;

    //FragColor = vec4(vec3(normalizedGray), 1.0);
    //// -----------------


    //// Windowing
    FragColor[0] = parse(clr[0]);
    FragColor[1] = parse(clr[1]);
    FragColor[2] = parse(clr[2]);
    FragColor[3] = clr[3];

    // TEST
    //vec4 clr = vec4(0.7, 0.8, 0.9, 1.0);
    //if(clr[0] > 0.0 ||
    //   clr[1] > 0.0 ||
    //   clr[2] > 0.0)
    //    clr[2] = 0.9;
    //else
    //    clr[0] = 0.9;

    //clr[0] = 0.0;

    //if(clr[1] > 0.0)
    //    clr[1] = 0.4;
    //else
    //    clr[1] = 0.9;

    //if(clr[2] > 0.0)
    //    clr[2] = 0.3;
    //else
    //    clr[2] = 0.9;

    //clr[3] = 1.0;
}
