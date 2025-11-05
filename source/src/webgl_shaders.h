// webgl_shaders.h - WebGL shader system for AssaultCube WASM
// Replaces OpenGL 1.x fixed-function pipeline with modern shaders
// Phase 4: Week 1 - Shader Infrastructure

#ifndef WEBGL_SHADERS_H
#define WEBGL_SHADERS_H

#ifdef __EMSCRIPTEN__

#include <GLES2/gl2.h>
#include "cube.h"

// ============================================================================
// SHADER PROGRAM MANAGEMENT
// ============================================================================

struct ShaderProgram {
    GLuint program;
    GLuint vertexShader;
    GLuint fragmentShader;

    // Common vertex attributes
    GLint aPosition;
    GLint aTexCoord;
    GLint aColor;
    GLint aNormal;

    // Common uniforms
    GLint uMVPMatrix;        // Model-View-Projection matrix
    GLint uModelViewMatrix;  // Model-View matrix
    GLint uProjectionMatrix; // Projection matrix
    GLint uTexture;          // Texture sampler
    GLint uColor;            // Uniform color
    GLint uUseTexture;       // Whether to sample texture
    GLint uAlpha;            // Alpha transparency

    // Lighting uniforms (for future use)
    GLint uLightPos;
    GLint uLightColor;
    GLint uAmbient;

    bool valid;

    ShaderProgram() : program(0), vertexShader(0), fragmentShader(0),
                      aPosition(-1), aTexCoord(-1), aColor(-1), aNormal(-1),
                      uMVPMatrix(-1), uModelViewMatrix(-1), uProjectionMatrix(-1),
                      uTexture(-1), uColor(-1), uUseTexture(-1), uAlpha(-1),
                      uLightPos(-1), uLightColor(-1), uAmbient(-1),
                      valid(false) {}
};

// ============================================================================
// SHADER COMPILATION & LINKING
// ============================================================================

// Compile a shader from source string
GLuint compileShader(GLenum type, const char* source);

// Link vertex and fragment shaders into a program
GLuint linkShaderProgram(GLuint vertexShader, GLuint fragmentShader);

// Create a complete shader program from vertex and fragment source
ShaderProgram* createShaderProgram(const char* vertexSource, const char* fragmentSource);

// Cleanup shader program
void destroyShaderProgram(ShaderProgram* program);

// ============================================================================
// BUILT-IN SHADERS
// ============================================================================

// Basic shader for textured + colored geometry
extern ShaderProgram* g_basicShader;

// UI/HUD shader (2D, no lighting)
extern ShaderProgram* g_hudShader;

// Text rendering shader
extern ShaderProgram* g_textShader;

// Initialize all built-in shaders
bool initWebGLShaders();

// Cleanup all shaders
void cleanupWebGLShaders();

// ============================================================================
// VERTEX BUFFER OBJECT (VBO) HELPERS
// ============================================================================

struct VertexPTC {  // Position, TexCoord, Color
    float x, y, z;       // Position
    float u, v;          // Texture coordinates
    float r, g, b, a;    // Color (0.0 - 1.0)
};

struct VertexBatch {
    GLuint vbo;
    VertexPTC* vertices;
    int count;
    int capacity;
    GLenum mode;  // GL_TRIANGLES, GL_QUADS, etc.

    VertexBatch(int initialCapacity = 1024);
    ~VertexBatch();

    void clear();
    void addVertex(float x, float y, float z, float u, float v, float r, float g, float b, float a);
    void addQuad(float x1, float y1, float x2, float y2, float z,
                 float u1, float v1, float u2, float v2,
                 float r, float g, float b, float a);
    void upload();  // Upload to GPU
    void draw(ShaderProgram* shader);
};

// ============================================================================
// MATRIX STACK (replaces glPushMatrix/glPopMatrix)
// ============================================================================

class MatrixStack {
private:
    vector<glmatrixf> stack;
    glmatrixf current;

public:
    MatrixStack();

    void push();
    void pop();
    void loadIdentity();
    void loadMatrix(const glmatrixf& m);
    void multMatrix(const glmatrixf& m);

    // Transform operations
    void translate(float x, float y, float z);
    void rotate(float angle, float x, float y, float z);
    void scale(float x, float y, float z);

    // Projection helpers
    void perspective(float fovy, float aspect, float znear, float zfar);
    void ortho(float left, float right, float bottom, float top, float znear, float zfar);

    // Get current matrix
    const glmatrixf& top() const { return current; }
    glmatrixf& top() { return current; }

    // Get matrix data for shader uniform
    const float* data() const { return current.v; }
};

// ============================================================================
// GLOBAL MATRIX STACKS
// ============================================================================

extern MatrixStack g_modelViewMatrix;
extern MatrixStack g_projectionMatrix;

// ============================================================================
// RENDERING STATE
// ============================================================================

struct WebGLRenderState {
    ShaderProgram* currentShader;
    GLuint currentTexture;
    GLenum currentBlendSrc;
    GLenum currentBlendDst;
    bool depthTestEnabled;
    bool blendEnabled;
    bool cullingEnabled;

    WebGLRenderState() : currentShader(nullptr), currentTexture(0),
                         currentBlendSrc(GL_SRC_ALPHA), currentBlendDst(GL_ONE_MINUS_SRC_ALPHA),
                         depthTestEnabled(true), blendEnabled(false), cullingEnabled(true) {}
};

extern WebGLRenderState g_renderState;

// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

// Set active shader program
void useShader(ShaderProgram* shader);

// Update MVP matrix from current matrix stacks
void updateMVPMatrix(ShaderProgram* shader);

// Bind texture and update shader uniform
void bindTexture(ShaderProgram* shader, GLuint texture);

// Set uniform color
void setUniformColor(ShaderProgram* shader, float r, float g, float b, float a);

// Enable/disable vertex attributes
void enableVertexAttributes(ShaderProgram* shader);
void disableVertexAttributes(ShaderProgram* shader);

// ============================================================================
// WEBGL ERROR CHECKING
// ============================================================================

// Check for WebGL errors and log them
bool checkGLError(const char* where);

// ============================================================================
// SHADER SOURCE STRINGS
// ============================================================================

// Basic vertex shader source
extern const char* basicVertexShaderSource;

// Basic fragment shader source
extern const char* basicFragmentShaderSource;

// HUD/2D vertex shader source
extern const char* hudVertexShaderSource;

// HUD/2D fragment shader source
extern const char* hudFragmentShaderSource;

// Text rendering fragment shader
extern const char* textFragmentShaderSource;

#endif // __EMSCRIPTEN__

#endif // WEBGL_SHADERS_H
