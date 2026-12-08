#include "texture.hpp"
#include <iostream>
#include <stb_image/stb_image.h>

Texture::Texture(const std::string& path)
{
    // Texture wrapping
    // str is equivalent to xyz (r is for 3d textures)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_MIRRORED_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_MIRRORED_REPEAT);

    // Texture filtering
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glGenTextures(1, &this->textureId);  
    glBindTexture(GL_TEXTURE_2D, this->textureId);

    // load and generate the texture
    int width, height, nrChannels;
    unsigned char *data = stbi_load(path.c_str(), &width, &height, &nrChannels, 0);
    if (data)
    {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    else
    {
        std::cout << "Failed to load texture at path " << path << std::endl;
    }

    stbi_image_free(data);
}

void Texture::bind(uint8_t locationIndex)
{
    glActiveTexture(GL_TEXTURE0 + locationIndex);
    glBindTexture(GL_TEXTURE_2D, this->textureId);
}