// webgl_shaders.cpp - WebGL shader system implementation
// Phase 4: Week 1 - Shader Infrastructure

#include "cube.h"

#ifdef __EMSCRIPTEN__

#include "webgl_shaders.h"
#include <emscripten.h>
#include <emscripten/html5.h>

// ============================================================================
// GLOBAL STATE
// ============================================================================

ShaderProgram* g_basicShader = nullptr;
ShaderProgram* g_hudShader = nullptr;
ShaderProgram* g_textShader = nullptr;

MatrixStack g_modelViewMatrix;
MatrixStack g_projectionMatrix;

WebGLRenderState g_renderState;

// ============================================================================
// SHADER SOURCE CODE
// ============================================================================

const char* basicVertexShaderSource = R"(
attribute vec3 aPosition;
attribute vec2 aTexCoord;
attribute vec4 aColor;

uniform mat4 uMVPMatrix;

varying vec2 vTexCoord;
varying vec4 vColor;

void main() {
    gl_Position = uMVPMatrix * vec4(aPosition, 1.0);
    vTexCoord = aTexCoord;
    vColor = aColor;
}
)";

const char* basicFragmentShaderSource = R"(
precision mediump float;

uniform sampler2D uTexture;
uniform int uUseTexture;
uniform vec4 uColor;

varying vec2 vTexCoord;
varying vec4 vColor;

void main() {
    vec4 color = vColor;
    if (uUseTexture == 1) {
        color = color * texture2D(uTexture, vTexCoord);
    }
    color = color * uColor;
    gl_FragColor = color;
}
)";

const char* hudVertexShaderSource = R"(
attribute vec3 aPosition;
attribute vec2 aTexCoord;
attribute vec4 aColor;

uniform mat4 uMVPMatrix;

varying vec2 vTexCoord;
varying vec4 vColor;

void main() {
    gl_Position = uMVPMatrix * vec4(aPosition, 1.0);
    vTexCoord = aTexCoord;
    vColor = aColor;
}
)";

const char* hudFragmentShaderSource = R"(
precision mediump float;

uniform sampler2D uTexture;
uniform int uUseTexture;

varying vec2 vTexCoord;
varying vec4 vColor;

void main() {
    if (uUseTexture == 1) {
        gl_FragColor = texture2D(uTexture, vTexCoord) * vColor;
    } else {
        gl_FragColor = vColor;
    }
}
)";

const char* textFragmentShaderSource = R"(
precision mediump float;

uniform sampler2D uTexture;
varying vec2 vTexCoord;
varying vec4 vColor;

void main() {
    float alpha = texture2D(uTexture, vTexCoord).a;
    gl_FragColor = vec4(vColor.rgb, vColor.a * alpha);
}
)";

// ============================================================================
// SHADER COMPILATION & LINKING
// ============================================================================

GLuint compileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    if (shader == 0) {
        conoutf("WebGL: Failed to create shader");
        return 0;
    }

    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);

    // Check compilation status
    GLint compiled = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);

    if (!compiled) {
        GLint infoLen = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infoLen);
        if (infoLen > 1) {
            char* infoLog = (char*)malloc(infoLen);
            glGetShaderInfoLog(shader, infoLen, NULL, infoLog);
            conoutf("WebGL Shader Compile Error: %s", infoLog);
            free(infoLog);
        }
        glDeleteShader(shader);
        return 0;
    }

    return shader;
}

GLuint linkShaderProgram(GLuint vertexShader, GLuint fragmentShader) {
    GLuint program = glCreateProgram();
    if (program == 0) {
        conoutf("WebGL: Failed to create program");
        return 0;
    }

    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    // Check link status
    GLint linked = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);

    if (!linked) {
        GLint infoLen = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &infoLen);
        if (infoLen > 1) {
            char* infoLog = (char*)malloc(infoLen);
            glGetProgramInfoLog(program, infoLen, NULL, infoLog);
            conoutf("WebGL Program Link Error: %s", infoLog);
            free(infoLog);
        }
        glDeleteProgram(program);
        return 0;
    }

    return program;
}

ShaderProgram* createShaderProgram(const char* vertexSource, const char* fragmentSource) {
    // Compile shaders
    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexSource);
    if (vertexShader == 0) return nullptr;

    GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentSource);
    if (fragmentShader == 0) {
        glDeleteShader(vertexShader);
        return nullptr;
    }

    // Link program
    GLuint program = linkShaderProgram(vertexShader, fragmentShader);
    if (program == 0) {
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return nullptr;
    }

    // Create shader program struct
    ShaderProgram* sp = new ShaderProgram();
    sp->program = program;
    sp->vertexShader = vertexShader;
    sp->fragmentShader = fragmentShader;

    // Get attribute locations
    sp->aPosition = glGetAttribLocation(program, "aPosition");
    sp->aTexCoord = glGetAttribLocation(program, "aTexCoord");
    sp->aColor = glGetAttribLocation(program, "aColor");
    sp->aNormal = glGetAttribLocation(program, "aNormal");

    // Get uniform locations
    sp->uMVPMatrix = glGetUniformLocation(program, "uMVPMatrix");
    sp->uModelViewMatrix = glGetUniformLocation(program, "uModelViewMatrix");
    sp->uProjectionMatrix = glGetUniformLocation(program, "uProjectionMatrix");
    sp->uTexture = glGetUniformLocation(program, "uTexture");
    sp->uColor = glGetUniformLocation(program, "uColor");
    sp->uUseTexture = glGetUniformLocation(program, "uUseTexture");
    sp->uAlpha = glGetUniformLocation(program, "uAlpha");
    sp->uLightPos = glGetUniformLocation(program, "uLightPos");
    sp->uLightColor = glGetUniformLocation(program, "uLightColor");
    sp->uAmbient = glGetUniformLocation(program, "uAmbient");

    sp->valid = true;
    return sp;
}

void destroyShaderProgram(ShaderProgram* program) {
    if (!program) return;
    if (program->program) glDeleteProgram(program->program);
    if (program->vertexShader) glDeleteShader(program->vertexShader);
    if (program->fragmentShader) glDeleteShader(program->fragmentShader);
    delete program;
}

// ============================================================================
// SHADER INITIALIZATION
// ============================================================================

bool initWebGLShaders() {
    conoutf("Initializing WebGL shaders...");

    // Create basic shader
    g_basicShader = createShaderProgram(basicVertexShaderSource, basicFragmentShaderSource);
    if (!g_basicShader) {
        conoutf("ERROR: Failed to create basic shader");
        return false;
    }

    // Create HUD shader
    g_hudShader = createShaderProgram(hudVertexShaderSource, hudFragmentShaderSource);
    if (!g_hudShader) {
        conoutf("ERROR: Failed to create HUD shader");
        return false;
    }

    // Create text shader (uses HUD vertex shader + text fragment shader)
    g_textShader = createShaderProgram(hudVertexShaderSource, textFragmentShaderSource);
    if (!g_textShader) {
        conoutf("ERROR: Failed to create text shader");
        return false;
    }

    conoutf("WebGL shaders initialized successfully");
    return true;
}

void cleanupWebGLShaders() {
    destroyShaderProgram(g_basicShader);
    destroyShaderProgram(g_hudShader);
    destroyShaderProgram(g_textShader);
    g_basicShader = nullptr;
    g_hudShader = nullptr;
    g_textShader = nullptr;
}

// ============================================================================
// VERTEX BATCH IMPLEMENTATION
// ============================================================================

VertexBatch::VertexBatch(int initialCapacity) :
    vbo(0), vertices(nullptr), count(0), capacity(initialCapacity), mode(GL_TRIANGLES) {
    vertices = new VertexPTC[capacity];
    glGenBuffers(1, &vbo);
}

VertexBatch::~VertexBatch() {
    if (vertices) delete[] vertices;
    if (vbo) glDeleteBuffers(1, &vbo);
}

void VertexBatch::clear() {
    count = 0;
}

void VertexBatch::addVertex(float x, float y, float z, float u, float v, float r, float g, float b, float a) {
    if (count >= capacity) {
        // Expand capacity
        int newCapacity = capacity * 2;
        VertexPTC* newVertices = new VertexPTC[newCapacity];
        memcpy(newVertices, vertices, count * sizeof(VertexPTC));
        delete[] vertices;
        vertices = newVertices;
        capacity = newCapacity;
    }

    VertexPTC& vtx = vertices[count++];
    vtx.x = x; vtx.y = y; vtx.z = z;
    vtx.u = u; vtx.v = v;
    vtx.r = r; vtx.g = g; vtx.b = b; vtx.a = a;
}

void VertexBatch::addQuad(float x1, float y1, float x2, float y2, float z,
                          float u1, float v1, float u2, float v2,
                          float r, float g, float b, float a) {
    // Triangle 1
    addVertex(x1, y1, z, u1, v1, r, g, b, a);
    addVertex(x2, y1, z, u2, v1, r, g, b, a);
    addVertex(x2, y2, z, u2, v2, r, g, b, a);

    // Triangle 2
    addVertex(x1, y1, z, u1, v1, r, g, b, a);
    addVertex(x2, y2, z, u2, v2, r, g, b, a);
    addVertex(x1, y2, z, u1, v2, r, g, b, a);
}

void VertexBatch::upload() {
    if (count == 0) return;
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, count * sizeof(VertexPTC), vertices, GL_STREAM_DRAW);
}

void VertexBatch::draw(ShaderProgram* shader) {
    static bool first_call = true;
    if (first_call) {
        conoutf("VertexBatch::draw: First call - mode=0x%04x, count=%d, vbo=%u", mode, count, vbo);
        first_call = false;
    }

    if (count == 0 || !shader || !shader->valid) return;

    // Clear any previous errors
    while (glGetError() != GL_NO_ERROR);

    upload();
    if (!checkGLError("upload")) return;

    // CRITICAL: Activate shader program BEFORE setting attributes/drawing
    useShader(shader);
    if (!checkGLError("useShader")) return;

    // Update MVP matrix uniform
    updateMVPMatrix(shader);
    if (!checkGLError("updateMVPMatrix")) return;

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    if (!checkGLError("glBindBuffer")) return;

    // Enable attributes
    if (shader->aPosition >= 0) {
        glEnableVertexAttribArray(shader->aPosition);
        if (!checkGLError("glEnableVertexAttribArray(aPosition)")) return;
        glVertexAttribPointer(shader->aPosition, 3, GL_FLOAT, GL_FALSE,
                             sizeof(VertexPTC), (void*)0);
        if (!checkGLError("glVertexAttribPointer(aPosition)")) return;
    }

    if (shader->aTexCoord >= 0) {
        glEnableVertexAttribArray(shader->aTexCoord);
        if (!checkGLError("glEnableVertexAttribArray(aTexCoord)")) return;
        glVertexAttribPointer(shader->aTexCoord, 2, GL_FLOAT, GL_FALSE,
                             sizeof(VertexPTC), (void*)(3 * sizeof(float)));
        if (!checkGLError("glVertexAttribPointer(aTexCoord)")) return;
    }

    if (shader->aColor >= 0) {
        glEnableVertexAttribArray(shader->aColor);
        if (!checkGLError("glEnableVertexAttribArray(aColor)")) return;
        glVertexAttribPointer(shader->aColor, 4, GL_FLOAT, GL_FALSE,
                             sizeof(VertexPTC), (void*)(5 * sizeof(float)));
        if (!checkGLError("glVertexAttribPointer(aColor)")) return;
    }

    // Draw
    conoutf("About to call glDrawArrays(mode=0x%04x, count=%d)", mode, count);
    glDrawArrays(mode, 0, count);
    if (!checkGLError("glDrawArrays")) return;

    // Disable attributes
    if (shader->aPosition >= 0) glDisableVertexAttribArray(shader->aPosition);
    if (shader->aTexCoord >= 0) glDisableVertexAttribArray(shader->aTexCoord);
    if (shader->aColor >= 0) glDisableVertexAttribArray(shader->aColor);

    conoutf("VertexBatch::draw: SUCCESS!");
}

// ============================================================================
// MATRIX STACK IMPLEMENTATION
// ============================================================================

MatrixStack::MatrixStack() {
    current.identity();
}

void MatrixStack::push() {
    stack.add(current);
}

void MatrixStack::pop() {
    if (stack.length() > 0) {
        current = stack.pop();
    }
}

void MatrixStack::loadIdentity() {
    current.identity();
}

void MatrixStack::loadMatrix(const glmatrixf& m) {
    current = m;
}

void MatrixStack::multMatrix(const glmatrixf& m) {
    glmatrixf result;
    result.mul(current, m);
    current = result;
}

void MatrixStack::translate(float x, float y, float z) {
    current.translate(x, y, z);
}

void MatrixStack::rotate(float angle, float x, float y, float z) {
    // Use rotate_around_x/y/z methods
    // For now, simple implementation for each axis
    float rad = angle * RAD;
    if (x != 0 && y == 0 && z == 0) {
        current.rotate_around_x(rad);
    } else if (y != 0 && x == 0 && z == 0) {
        current.rotate_around_y(rad);
    } else if (z != 0 && x == 0 && y == 0) {
        current.rotate_around_z(rad);
    } else {
        // TODO: Implement arbitrary axis rotation
        // For now, just apply in sequence (not ideal but works)
        if (x != 0) current.rotate_around_x(rad * x);
        if (y != 0) current.rotate_around_y(rad * y);
        if (z != 0) current.rotate_around_z(rad * z);
    }
}

void MatrixStack::scale(float x, float y, float z) {
    current.scale(x, y, z);
}

void MatrixStack::perspective(float fovy, float aspect, float znear, float zfar) {
    // Create perspective projection matrix manually
    float f = 1.0f / tanf(fovy * RAD / 2.0f);
    glmatrixf m;
    m.identity();
    m.v[0] = f / aspect;
    m.v[5] = f;
    m.v[10] = (zfar + znear) / (znear - zfar);
    m.v[11] = -1.0f;
    m.v[14] = (2.0f * zfar * znear) / (znear - zfar);
    m.v[15] = 0.0f;
    multMatrix(m);
}

void MatrixStack::ortho(float left, float right, float bottom, float top, float znear, float zfar) {
    // Create orthographic projection matrix manually
    glmatrixf m;
    m.identity();
    m.v[0] = 2.0f / (right - left);
    m.v[5] = 2.0f / (top - bottom);
    m.v[10] = -2.0f / (zfar - znear);
    m.v[12] = -(right + left) / (right - left);
    m.v[13] = -(top + bottom) / (top - bottom);
    m.v[14] = -(zfar + znear) / (zfar - znear);
    multMatrix(m);
}

// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

void useShader(ShaderProgram* shader) {
    if (!shader || !shader->valid) return;
    if (g_renderState.currentShader != shader) {
        glUseProgram(shader->program);
        g_renderState.currentShader = shader;
    }
}

void updateMVPMatrix(ShaderProgram* shader) {
    if (!shader || !shader->valid) return;

    // Compute MVP = Projection * ModelView
    glmatrixf mvp;
    mvp.mul(g_projectionMatrix.top(), g_modelViewMatrix.top());

    // Upload to shader
    if (shader->uMVPMatrix >= 0) {
        glUniformMatrix4fv(shader->uMVPMatrix, 1, GL_FALSE, mvp.v);
    }

    // Also upload separate matrices if shader uses them
    if (shader->uModelViewMatrix >= 0) {
        glUniformMatrix4fv(shader->uModelViewMatrix, 1, GL_FALSE, g_modelViewMatrix.data());
    }
    if (shader->uProjectionMatrix >= 0) {
        glUniformMatrix4fv(shader->uProjectionMatrix, 1, GL_FALSE, g_projectionMatrix.data());
    }
}

void bindTexture(ShaderProgram* shader, GLuint texture) {
    if (g_renderState.currentTexture != texture) {
        glBindTexture(GL_TEXTURE_2D, texture);
        g_renderState.currentTexture = texture;
    }

    if (shader && shader->uTexture >= 0) {
        glUniform1i(shader->uTexture, 0);  // Texture unit 0
    }

    if (shader && shader->uUseTexture >= 0) {
        glUniform1i(shader->uUseTexture, texture != 0 ? 1 : 0);
    }
}

void setUniformColor(ShaderProgram* shader, float r, float g, float b, float a) {
    if (shader && shader->uColor >= 0) {
        glUniform4f(shader->uColor, r, g, b, a);
    }
}

void enableVertexAttributes(ShaderProgram* shader) {
    if (!shader || !shader->valid) return;
    if (shader->aPosition >= 0) glEnableVertexAttribArray(shader->aPosition);
    if (shader->aTexCoord >= 0) glEnableVertexAttribArray(shader->aTexCoord);
    if (shader->aColor >= 0) glEnableVertexAttribArray(shader->aColor);
    if (shader->aNormal >= 0) glEnableVertexAttribArray(shader->aNormal);
}

void disableVertexAttributes(ShaderProgram* shader) {
    if (!shader || !shader->valid) return;
    if (shader->aPosition >= 0) glDisableVertexAttribArray(shader->aPosition);
    if (shader->aTexCoord >= 0) glDisableVertexAttribArray(shader->aTexCoord);
    if (shader->aColor >= 0) glDisableVertexAttribArray(shader->aColor);
    if (shader->aNormal >= 0) glDisableVertexAttribArray(shader->aNormal);
}

bool checkGLError(const char* where) {
    GLenum err = glGetError();
    if (err != GL_NO_ERROR) {
        const char* errStr = "UNKNOWN";
        switch (err) {
            case GL_INVALID_ENUM: errStr = "INVALID_ENUM"; break;
            case GL_INVALID_VALUE: errStr = "INVALID_VALUE"; break;
            case GL_INVALID_OPERATION: errStr = "INVALID_OPERATION"; break;
            case GL_OUT_OF_MEMORY: errStr = "OUT_OF_MEMORY"; break;
            case GL_INVALID_FRAMEBUFFER_OPERATION: errStr = "INVALID_FRAMEBUFFER_OPERATION"; break;
        }
        conoutf("WebGL Error in %s: %s (0x%x)", where, errStr, err);
        return false;
    }
    return true;
}

#endif // __EMSCRIPTEN__
