#pragma once

#include <string>

#include <glad/glad.h>


// struct TextureInfo
// {
//     std::string path;

//     TextureInfo(std::string path);
// };

class Texture
{
private:
    GLuint textureId;

public:
    // might be useful if textures will be created outside of this class
    // Texture(GLuint program);

    Texture(const std::string& path);

    void bind(uint8_t locationIndex);

    /**
     * @brief Returns true if the provided program ID is a texture
     * 
     * @param programID
     */
    static bool is_texture(GLuint programID);
};