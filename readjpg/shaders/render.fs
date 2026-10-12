#version 330 core
out vec4 FragColor;
in vec2 TexCoord;
// Windowing
uniform int   ppv;
uniform float wc;
uniform float ww;
uniform float max_pixel;
uniform int   max_pixeli;
uniform bool  inverted;
uniform bool  isSigned;

uniform sampler2D texture1;

float parse(float c)
{
    // CheckPPV
    // check if the pixel value matches the ppv and set alpha accordingly
    //if (ppv != 0)
    //{
    //    float targetValue = float(ppv) / float(max_pixeli);
    //    if (abs(c - targetValue) < 0.001) {
    //        return 0.0; // Mask out the pixel value
    //    }
    //    return targetValue;
    //}
    if (ww == 1.0) return c;
    if (c < wc - ww*0.5) return 0.0;
    //if (c == 0.0) return 0.0;
    c = c - (wc - ww*0.5);

    // if signed - unsigned conversion
    //if (isSigned) {
    //    c = c*0.5 + (max_pixel * 0.5);
    //}

    if (inverted) c = max_pixel - c;
    return c/ww;
}

vec4 CheckPPV(vec4 clr, float ppv)
{
    float targetValue = float(ppv) / float(max_pixeli);
    if (abs(clr.r - targetValue) < 0.001) {
        clr.a = 0.0; // Mask out the Alpha component
    } else {
        clr.a = 1.0;
    }
    return clr;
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
    //if (ppv != 0)
    //    clr = CheckPPV(clr, ppv);

    // try process PPV here


    //// Windowing
    FragColor[0] = parse(clr[0]);
    FragColor[1] = parse(clr[1]);
    FragColor[2] = parse(clr[2]);
    FragColor[3] = clr[3];

    //if (isSigned)
    //{
    //    vec3 visualizedColor = FragColor.rgb * 0.5 + 0.5; 
    //
    //    FragColor = vec4(visualizedColor, 1.0);
    //}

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
