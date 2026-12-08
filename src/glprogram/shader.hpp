#pragma once

#include <array>
#include <iostream>
#include <map>
#include <string>
#include <filesystem>

#include <glad/glad.h>

#include <glm/gtc/type_ptr.hpp>

#define SHADER_TYPES \
    X(COMPUTE)   \
    X(GEOMETRY)  \
    X(FRAGMENT)  \
    X(VERTEX)    \

#define X(type) type = GL_ ## type ## _SHADER,
enum class ShaderType
{
    SHADER_TYPES
};
#undef X

#define ASSERT_PROGRAM_ACTIVE assert_program_active(__FILE__, __LINE__)

struct ShaderInfo
{
    ShaderType type;
    std::string path;

    ShaderInfo(ShaderType type, const std::string& path);
};

class Shader
{
    // To make c++ shut up.
public: struct Uniform;
private:
    static inline bool s_uniformsInitialized = false;
    inline static GLint s_activeProgramId = -1;

    GLint programId;

    std::map<std::string, Uniform> namedUniforms;

    
    /**
     * @brief Initializes a map of uniform names to their internal locations,
     *        to reduce observation of OpenGL state
     */
    void initialize_uniforms();

    /**
    * @brief Compiles shader code at a given path.
    * s
    * @param shaderType Any shader type
    * @param path Path to shader file
    * @note Variadic functions cannot include non-trivial types (such as const std::string&), so this uses a C string
    * @return GLuint Location of compiled shader
    */
    static GLuint compile_shader_from_path(ShaderType shaderType, const char* path);
    // static void add_all_shader_include_strings();
    
    template<typename T>
    static GLenum get_gl_type_from_type_and_set()
    {
        return get_gl_type_from_type_and_set<T>(0, false, 0, {});
    }
    
    // template<typename T>
    // static GLenum get_gl_type_from_type_and_set(GLuint location, GLenum type, T value)
    // {
    //     return get_gl_type_from_type_and_set<T>(true, location, type, value);
    // }

    // Not proud of this, but it works for now...
    template<typename T>
    constexpr static GLenum get_gl_type_from_type_and_set(bool doSet, GLuint location, GLenum type, T value)
    {
        std::cerr << "Incorrect type inputted into get_gl_type_from_type_and_set\n";
        std::cerr << doSet << std::endl << location << std::endl << type << std::endl << value << std::endl;
    }

public:
    struct Uniform
    {
        GLint location;
        GLenum type;
    };

    struct AttribPointer
    {
        GLenum type;
        size_t size;
        GLint length;
        GLboolean normalized;

        template<typename T, GLint length = 1>
        constexpr static AttribPointer create(GLboolean normalized = false)
        {
            return AttribPointer::create(Shader::get_gl_type_from_type<T>(), sizeof(T), length, normalized);
        }

        constexpr static AttribPointer create(GLenum glConstType, size_t typeSize, GLint length = 1, GLboolean normalized = false)
        {
            return { glConstType, typeSize, length, normalized };
        }
    };


    static const inline std::filesystem::path shaderIncludePath = "shaders/include";

    // stringize the types as an array
    #define X(type) std::string(#type),
    static const inline std::array shaderTypeStrings{ SHADER_TYPES };
    #undef X
  

    // might be useful if shaders will be created outside of this class
    // Shader(GLuint program);

    // reads and compiles the shader
    Shader(std::initializer_list<ShaderInfo> shaderInfos);

    static Shader create_pipeline(const std::string& vertexPath, const std::string& fragmentPath);
    static Shader create_compute(const std::string& computePath);


    void use();

    GLint get_program_id() { return programId; }

    static GLint get_active_program_id() { return s_activeProgramId; }
    bool is_active_program() { return programId == get_active_program_id(); }

    // Using ASSERT_PROGRAM_ACTIVE automatically fills file and line with built in macros.
    // File and line are supplied through __FILE__ and __LINE__, respectively
    void assert_program_active(const char* file, int32_t line)
    {
        if (!is_active_program())
        {
            std::cerr << "In file '" << file << "', line " << line << ": ";
            std::cerr << "The GL Program must be active before this function may be used." << std::endl;
        }
    }


    // utility uniform functions
    /**
     * @brief Get the GL location of a named uniform
     * 
     * @param name Name of the uniform
     * @return GLint The location of the uniform
     */
    Uniform get_uniform_from_name(const std::string& name) const;

    /**
     * @brief Returns true if the provided program ID is a shader
     * @remark Non-trivial processing time. GLFW state is not effeciently observed
     * 
     * @param programID
     */
    static bool is_shader(GLuint programID);

    /**
     * @brief Get the name of the inputted type of shader
     * 
     * @param shaderType Any shader type
     * @return std::string ShaderType stringized at preprocessing time
     */
    static const std::string& get_shader_type_string(ShaderType shaderType);


    template<typename T>
    static GLenum get_gl_type_from_type()
    {
        return get_gl_type_from_type_and_set<T>();
    }

    template <typename T>
    void set_uniform(const std::string &name, T value)
    {
        ASSERT_PROGRAM_ACTIVE;

        Shader::Uniform uniform = this->get_uniform_from_name(name);

        GLenum valueGlType = this->get_gl_type_from_type_and_set<T>(true, uniform.location, uniform.type, value);

        if (valueGlType != uniform.type)
        {
            std::cerr << "Uniform type does not match inputted type \"" << typeid(T).name() << "\"!";
        }
    }
};


// For some reason, C++ makes me want to write code like this.
// If the inputted value matches the type "matchType", check if the corresponding
//  GLenum type matches the cached uniform type (associated with the inputted name),
//  then set the uniform using a GLAD macro and store the corresponding GLenum type
#define DEFINE_FROM_TYPE(specialType, glType, macroType, finalValue, ...) \
    template <> \
        inline GLenum Shader::get_gl_type_from_type_and_set<specialType>(bool doSet, GLuint location, GLenum type, specialType value) \
        { if (doSet && type == glType) glUniform ## macroType (location, __VA_ARGS__ finalValue); return glType; }

#define DEFINE_1_FROM_TYPE(matchType, glType, macroType) \
    DEFINE_FROM_TYPE(matchType, glType, macroType, value)
#define DEFINE_V_FROM_TYPE(matchType, glType, macroType) \
    DEFINE_FROM_TYPE(matchType, glType, macroType ## v, glm::value_ptr(value), 1,)
#define DEFINE_M_FROM_TYPE(matchType, glType, macroType) \
    DEFINE_FROM_TYPE(matchType, glType, macroType, glm::value_ptr(value), 1, false,)

DEFINE_1_FROM_TYPE(GLfloat,   GL_FLOAT,      1f)
DEFINE_V_FROM_TYPE(glm::vec2, GL_FLOAT_VEC2, 2f)
DEFINE_V_FROM_TYPE(glm::vec3, GL_FLOAT_VEC3, 3f)
DEFINE_V_FROM_TYPE(glm::vec4, GL_FLOAT_VEC4, 4f)
DEFINE_1_FROM_TYPE(GLdouble,   GL_DOUBLE,       1d)
DEFINE_V_FROM_TYPE(glm::dvec2, GL_DOUBLE_VEC2,  2d)
DEFINE_V_FROM_TYPE(glm::dvec3, GL_DOUBLE_VEC3,  3d)
DEFINE_V_FROM_TYPE(glm::dvec4, GL_DOUBLE_VEC4,  4d)
DEFINE_1_FROM_TYPE(GLint,      GL_INT,      1i)
DEFINE_V_FROM_TYPE(glm::ivec2, GL_INT_VEC2, 2i)
DEFINE_V_FROM_TYPE(glm::ivec3, GL_INT_VEC3, 3i)
DEFINE_V_FROM_TYPE(glm::ivec4, GL_INT_VEC4, 4i)
DEFINE_1_FROM_TYPE(GLuint,     GL_UNSIGNED_INT,      1ui)
DEFINE_V_FROM_TYPE(glm::uvec2, GL_UNSIGNED_INT_VEC2, 2ui)
DEFINE_V_FROM_TYPE(glm::uvec3, GL_UNSIGNED_INT_VEC3, 3ui)
DEFINE_V_FROM_TYPE(glm::uvec4, GL_UNSIGNED_INT_VEC4, 4ui)
DEFINE_1_FROM_TYPE(GLboolean,  GL_BOOL,      1i)
// DEFINE_V_FROM_TYPE(glm::bvec2, GL_BOOL_VEC2, 2i)
// DEFINE_V_FROM_TYPE(glm::bvec3, GL_BOOL_VEC3, 3i)
// DEFINE_V_FROM_TYPE(glm::bvec4, GL_BOOL_VEC4, 4i)
// DEFINE_M_FROM_TYPE(glm::mat2, GL_FLOAT_MAT2, Matrix2f)
// DEFINE_M_FROM_TYPE(glm::mat3, GL_FLOAT_MAT3, Matrix3f)
// DEFINE_M_FROM_TYPE(glm::mat4, GL_FLOAT_MAT4, Matrix4f)
// DEFINE_M_FROM_TYPE(glm::mat2x3, GL_FLOAT_MAT2x3, Matrix2x3f)
// DEFINE_M_FROM_TYPE(glm::mat2x4, GL_FLOAT_MAT2x4, Matrix2x4f)
// DEFINE_M_FROM_TYPE(glm::mat3x2, GL_FLOAT_MAT3x2, Matrix3x2f)
// DEFINE_M_FROM_TYPE(glm::mat3x4, GL_FLOAT_MAT3x4, Matrix3x4f)
// DEFINE_M_FROM_TYPE(glm::mat4x2, GL_FLOAT_MAT4x2, Matrix4x2f)
// DEFINE_M_FROM_TYPE(glm::mat4x3, GL_FLOAT_MAT4x3, Matrix4x3f)
        
#undef SET_FROM_TYPE_MATCH
#undef SET_1_FROM_TYPE_MATCH
#undef SET_V_FROM_TYPE_MATCH
#undef SET_M_FROM_TYPE_MATCH

// class PipelineShader
// {
// private:
//     Shader pipelineShader;

// public:
//     PipelineShader(const std::string& vertexPath, const std::string& fragmentPath);

//     Shader get() { return pipelineShader; };
// };

// class ComputeShader
// {
// private:
//     Shader computeShader;

// public:
//     ComputeShader(const std::string& computePath);

//     Shader get() { return computeShader; };

//     void dispatch_indirect();
//     void dispatch(int32_t x = 1, int32_t y = 1, int32_t z = 1);
// };