// Temporary OpenGL 1.x compatibility stubs for AssaultCube WASM
// These are placeholder implementations to allow linking
// Phase 4 will replace these with proper WebGL implementations

#include "cube.h"

// These legacy OpenGL 1.x functions don't exist in WebGL
// We provide stubs here just to allow linking
// Proper WebGL implementation will come in Phase 4

extern "C" {

// Immediate mode rendering stubs (will be replaced with VBOs)
void glBegin(unsigned int mode) {
    // TODO Phase 4: Replace with VBO rendering
}

void glEnd() {
    // TODO Phase 4: Flush VBO
}

// Vertex specification stubs
void glVertex2d(double x, double y) {
    // TODO Phase 4: Add to vertex buffer
}

void glVertex2f(float x, float y) {
    // TODO Phase 4: Add to vertex buffer
}

void glVertex3f(float x, float y, float z) {
    // TODO Phase 4: Add to vertex buffer
}

void glVertex3d(double x, double y, double z) {
    // TODO Phase 4: Add to vertex buffer
}

void glVertex4f(float x, float y, float z, float w) {
    // TODO Phase 4: Add to vertex buffer
}

// Color specification stubs
void glColor3d(double r, double g, double b) {
    // TODO Phase 4: Set current color
}

void glColor3f(float r, float g, float b) {
    // TODO Phase 4: Set current color
}

void glColor4f(float r, float g, float b, float a) {
    // TODO Phase 4: Set current color
}

void glColor3ub(unsigned char r, unsigned char g, unsigned char b) {
    // TODO Phase 4: Set current color
}

void glColor4ub(unsigned char r, unsigned char g, unsigned char b, unsigned char a) {
    // TODO Phase 4: Set current color
}

// Texture coordinate stubs
void glTexCoord2f(float s, float t) {
    // TODO Phase 4: Set tex coords
}

void glTexCoord2d(double s, double t) {
    // TODO Phase 4: Set tex coords
}

// Normal vector stubs
void glNormal3f(float x, float y, float z) {
    // TODO Phase 4: Set normal
}

// Matrix stack stubs (will use manual matrix math)
void glPushMatrix() {
    // TODO Phase 4: Manual matrix stack
}

void glPopMatrix() {
    // TODO Phase 4: Manual matrix stack
}

void glLoadIdentity() {
    // TODO Phase 4: Identity matrix
}

void glTranslatef(float x, float y, float z) {
    // TODO Phase 4: Translation matrix
}

void glRotatef(float angle, float x, float y, float z) {
    // TODO Phase 4: Rotation matrix
}

void glScalef(float x, float y, float z) {
    // TODO Phase 4: Scale matrix
}

// Deprecated state functions
void glShadeModel(unsigned int mode) {
    // Not needed in WebGL
}

void glAlphaFunc(unsigned int func, float ref) {
    // Done in shader
}

void glPolygonMode(unsigned int face, unsigned int mode) {
    // Limited support in WebGL
}

// Display list stubs (will be replaced)
unsigned int glGenLists(int range) {
    return 1; // Dummy
}

void glNewList(unsigned int list, unsigned int mode) {
}

void glEndList() {
}

void glCallList(unsigned int list) {
}

void glDeleteLists(unsigned int list, int range) {
}

// Legacy lighting (will use shaders)
void glLightf(unsigned int light, unsigned int pname, float param) {
}

void glLightfv(unsigned int light, unsigned int pname, const float *params) {
}

void glMaterialf(unsigned int face, unsigned int pname, float param) {
}

void glMaterialfv(unsigned int face, unsigned int pname, const float *params) {
}

} // extern "C"

// Note: These are temporary stubs only!
// Phase 4 will implement proper WebGL rendering with:
// - VBOs for all geometry
// - Vertex and fragment shaders
// - Manual matrix math
// - Modern OpenGL ES 2.0 / WebGL practices
