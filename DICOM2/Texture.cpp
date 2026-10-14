/*
 * Copyright(C) 2026 Igor Kravchenko <igorkrav@gmail.com>
 * 
 * Licensed under the MIT License. 
 * See the LICENSE file in the project root for full license information.
 */

#include "Texture.h"
#include <GL/glew.h>
#include <iostream>

Texture::Texture(int width, int height, int channels, unsigned char* data, int precision)
    : width(width), height(height)
    , channels(channels)
    , texture(-1)
    , precision(precision)
    , format(GL_RGBA)
    , internalFormat(GL_RGBA)
    , dataType(GL_UNSIGNED_BYTE)
{
    update(width, height, data);
}

Texture::~Texture()
{
    if (texture != -1) {
        glDeleteTextures(1, &texture);
    }
}

void Texture::update(int width, int height, unsigned char* data)
{
    if (texture == -1) {
        glGenTextures(1, &texture);
    }

    format = GL_RGBA;
    internalFormat = GL_RGBA;
    dataType = GL_UNSIGNED_BYTE;
    switch (precision)
    {
    case 8:
        dataType = GL_UNSIGNED_BYTE;
        break;
    case 12:
        /*
        - GL_R16 or GL_R16F, the texture() function will return
            a floating-point value in the 0.0 to 1.0 range
        - GL_R16UI (Unsigned Integer internal format),
            the texture() function will return the exact, raw integer value
            in the 0 to 65535 range.
        */
        dataType = GL_UNSIGNED_SHORT;
        break;
    case 16:
        dataType = GL_UNSIGNED_SHORT;
        break;
    default:
        std::cout << "Wrong color bits number: " << precision << "\n";
        return;
    }

    switch (channels) {
    case 1:
        format = GL_RED;
        internalFormat = (precision==8) ? GL_RED : GL_R16;
        break;
    case 3:
        format = GL_RGB;
        internalFormat = GL_RGBA;
        break;
    case 4:
        format = GL_RGBA;
        internalFormat = GL_RGBA;
        break;
    default:
        std::cout << "Wrong color channels number: " << channels << "\n";
        return;
    }
    glBindTexture(GL_TEXTURE_2D, texture);

    // Texture wrapping and filtering parameters
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // Upload the raw RGB TurboJPEG buffer to GPU memory

    // for 16bit
    if (precision>8)
        glPixelStorei(GL_UNPACK_ALIGNMENT, 2);
    else
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexImage2D(GL_TEXTURE_2D,
        0, internalFormat, width, height,
        0, format, dataType, data);

    const auto er = glGetError();

    glGenerateMipmap(GL_TEXTURE_2D);

    // Set up smooth filtering parameters
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    // Trilinear filtering for smooth zoom out/downscaling
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    // Standard bilinear filtering for zoom in/upscaling
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
}
