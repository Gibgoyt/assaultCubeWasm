# AssaultCube WebAssembly Port - Complete Implementation Plan

## 🎯 Project Goal

Port the AssaultCube game client to WebAssembly for **offline single-player browser gameplay** with bot opponents.

## 📊 Executive Summary

After extremely thorough analysis of the AssaultCube codebase, we've confirmed:

✅ **FEASIBLE**: Offline WASM client with embedded server is possible
✅ **NO NETWORKING NEEDED** (initially): Use existing `localconnect()` mode
✅ **BOT AI INCLUDED**: Single-player gameplay against AI opponents
✅ **EMBEDDED SERVER REQUIRED**: But it's browser-compatible (no UDP/threading)

## 🔍 Key Discovery

**AssaultCube client REQUIRES an embedded server even for single-player**. This is NOT a problem because:
- Server runs in same thread (no threading complexity)
- Uses function calls, not network sockets (no WebSocket needed initially)
- Already has offline mode via `localconnect()` - we just leverage it!

## 📁 Files Created (Phase 1 Complete)

### 1. Build Configuration
**File**: `source/src/Makefile.wasm`
- Emscripten build system
- Compiler: `em++` with flags `-DSTANDALONE -DNO_ENET_NETWORK`
- Outputs: HTML + JS + WASM + preloaded assets
- Asset preloading: `--preload-file packages@/packages`

### 2. Network Stub
**File**: `source/src/enet_stub.cpp` (~400 lines)
- Replaces ENet networking library
- All functions stubbed for offline-only operation
- Packet structures preserved for internal messaging
- No actual socket/network operations

### 3. Client Offline Mode
**File**: `source/src/client_wasm.cpp` (~300 lines)
- Replaces `client.cpp` network connection code
- Stubs: connect, disconnect, LAN, server browser
- Keeps: `c2sinfo()` for client updates
- Routes packets to embedded server via `localclienttoserver()`

### 4. Documentation
**Files**:
- `source/src/WASM_BUILD.md` - Build guide and technical details
- `IMPLEMENTATION_PLAN.md` - This file

## 🏗️ Architecture

```
Browser
 ├─ HTML/JavaScript (UI)
 ├─ WebAssembly Runtime
 │   └─ AssaultCube Binary
 │       ├─ Client (rendering, input, UI)
 │       ├─ Embedded Server (game logic, physics, bots)
 │       └─ localconnect() - Direct C++ calls
 │
 └─ Browser APIs
     ├─ WebGL (rendering)
     ├─ Web Audio (sound)
     ├─ Pointer Lock (mouse)
     └─ Keyboard Events (controls)
```

## 📋 Implementation Phases

### Phase 1: Build System Setup ✅ COMPLETE
- [x] Create Makefile.wasm
- [x] Create enet_stub.cpp
- [x] Create client_wasm.cpp
- [x] Write comprehensive documentation

**Time Invested**: ~2-3 hours
**Status**: Ready for first compilation attempt

---

### Phase 2: Initial Compilation (Week 1)
**Goal**: Get code to compile to WASM (will have many errors to fix)

**Tasks**:
1. Test Emscripten build
   ```bash
   cd source/src
   make -f Makefile.wasm wasm_client 2>&1 | tee build.log
   ```

2. Fix compilation errors systematically:
   - Missing headers
   - Undefined references
   - Type mismatches
   - Platform-specific code

3. Add missing declarations/stubs as needed

**Expected Issues**:
- OpenGL function calls (need WebGL conversion)
- ENet type mismatches
- Platform-specific code (macOS/Windows)
- Missing SDL2 functions

**Success Criteria**: Clean compilation (may not run yet)

---

### Phase 3: Main Loop Conversion (Week 2)
**Goal**: Adapt main game loop for browser event system

**Current Code** (`main.cpp` lines 1522-1597):
```cpp
for(;;) {  // Blocking infinite loop
    int millis = SDL_GetTicks() - clockrealbase;
    checkinput();
    updateworld(curtime, lastmillis);
    serverslice(0);
    gl_drawframe(screenw, screenh, fps, elapsed);
    SDL_GL_SwapWindow(screen);
}
```

**Target Code**:
```cpp
void main_loop_iteration() {
    static int lastframe = 0;
    int millis = SDL_GetTicks() - clockrealbase;
    checkinput();
    updateworld(curtime, lastmillis);
    serverslice(0);
    gl_drawframe(screenw, screenh, fps, elapsed);
    SDL_GL_SwapWindow(screen);
}

int main(int argc, char **argv) {
    // ... initialization ...
    emscripten_set_main_loop(main_loop_iteration, 0, 1);
    return 0;
}
```

**Files to Modify**:
- `main.cpp` - Replace for(;;) loop

**Success Criteria**: Game loop runs in browser without blocking

---

### Phase 4: WebGL Rendering (Weeks 3-5) ⚠️ MAJOR WORK
**Goal**: Convert OpenGL 1.x fixed-function to WebGL shaders

**Challenge**: AssaultCube uses old OpenGL (glBegin/glEnd, matrix stacks)
**Solution**: Rewrite with VBOs + shaders

#### Shader Infrastructure (Week 3)
Create new file: `source/src/webgl_shaders.cpp`

**Basic Vertex Shader**:
```glsl
attribute vec3 position;
attribute vec2 texcoord;
attribute vec4 color;

uniform mat4 u_mvpMatrix;

varying vec2 v_texcoord;
varying vec4 v_color;

void main() {
    gl_Position = u_mvpMatrix * vec4(position, 1.0);
    v_texcoord = texcoord;
    v_color = color;
}
```

**Basic Fragment Shader**:
```glsl
precision mediump float;

uniform sampler2D u_texture;
varying vec2 v_texcoord;
varying vec4 v_color;

void main() {
    gl_FragColor = texture2D(u_texture, v_texcoord) * v_color;
}
```

**Tasks**:
1. Create shader loader system
2. Create VBO helper functions
3. Replace matrix stack with manual math
4. Test with simple triangle

#### Core Rendering Conversion (Week 4)
**File**: `rendergl.cpp` (~1200 lines)

**Convert**:
- `gl_init()` - WebGL context setup
- `gl_drawframe()` - Main render function
- Matrix operations → use existing `glmatrixf` class
- `glBegin/glEnd` → VBO rendering

**Example Conversion**:
```cpp
// Before (Fixed Function)
glBegin(GL_TRIANGLES);
glTexCoord2f(u, v); glVertex3f(x, y, z);
glEnd();

// After (WebGL)
float vertices[] = {x, y, z, u, v};
GLuint vbo;
glGenBuffers(1, &vbo);
glBindBuffer(GL_ARRAY_BUFFER, vbo);
glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
glVertexAttribPointer(0, 3, GL_FLOAT, false, 5*sizeof(float), 0);
glVertexAttribPointer(1, 2, GL_FLOAT, false, 5*sizeof(float), (void*)(3*sizeof(float)));
glDrawArrays(GL_TRIANGLES, 0, 1);
```

#### World Rendering (Week 5)
**Files**:
- `rendercubes.cpp` - Cube geometry to VBOs
- `rendermodel.cpp` - MD2/MD3 models
- `rendertext.cpp` - Font rendering
- `renderhud.cpp` - HUD elements
- `renderparticles.cpp` - Particles
- `shadow.cpp` - Shadows
- `water.cpp` - Water

**Strategy**: Convert one file at a time, test after each

**Success Criteria**: World renders correctly in browser

---

### Phase 5: Input Handling (Week 6)
**Goal**: Adapt SDL input for browser

**Current Code** (`main.cpp` lines 846-1024):
```cpp
void checkinput() {
    SDL_Event event;
    while(SDL_PollEvent(&event)) {
        // Process events
    }
}
```

**Browser Adaptations Needed**:
1. Pointer Lock for FPS mouse control
   ```cpp
   #ifdef __EMSCRIPTEN__
   emscripten_request_pointerlock("#canvas", true);
   #endif
   ```

2. Prevent default browser shortcuts
   ```cpp
   emscripten_set_keydown_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW,
                                   NULL, true, key_callback);
   ```

3. Handle focus/blur events

**Files to Modify**:
- `main.cpp` - Input processing

**Success Criteria**: WASD movement + mouse look works

---

### Phase 6: Web Audio (Week 7)
**Goal**: Replace OpenAL with Web Audio API

**Current Code** (`openal.cpp` ~400 lines):
```cpp
alGenSources(1, &source);
alSourcePlay(source);
alSource3f(source, AL_POSITION, x, y, z);
```

**Web Audio Replacement**:
```javascript
// Via EM_ASM or JavaScript library
var ctx = new (window.AudioContext || window.webkitAudioContext)();
var source = ctx.createBufferSource();
var panner = ctx.createPanner();
panner.setPosition(x, y, z);
source.connect(panner).connect(ctx.destination);
source.start(0);
```

**Implementation**:
Create `openal_wasm.cpp` wrapper using EM_ASM

**Files to Modify**:
- `openal.cpp` → `openal_wasm.cpp`
- `oggstream.cpp` - Music streaming
- `audiomanager.cpp` - Minor adjustments

**Success Criteria**: Sound effects and music play

---

### Phase 7: Asset Pipeline (Week 8)
**Goal**: Optimize asset loading for web

**Strategy**:
1. Use `--preload-file` for essential assets
   - 1-2 maps
   - Core textures
   - Player models
   - Essential sounds

2. Progressive loading for optional content
3. Compression (gzip, Brotli)

**Asset Size Estimates**:
- Maps: ~10-20MB (preload 2-3 maps)
- Textures: ~50MB
- Models: ~20MB
- Audio: ~30MB
- **Total**: ~100-150MB preloaded

**Optimizations**:
- Texture compression (ETC1/DXT if supported)
- Audio compression (OGG Vorbis already used)
- Lazy loading for non-essential assets

**Success Criteria**: Loads in < 10 seconds on decent connection

---

### Phase 8: Bot Mode Testing (Week 9)
**Goal**: Verify offline gameplay works

**Test Scenario**:
```javascript
// In browser console or startup script
Module.ccall('connectserv', 'void', ['string', 'number', 'string'],
             ['localhost', 0, '']);  // Should fail gracefully

// Start bot match
Module.ccall('execute', 'void', ['string'],
             ['/newgame 8 ac_complex']);
```

**Bot Commands**:
- `/newgame 8 <mapname>` - Bot deathmatch
- `/addbot` - Add AI opponent
- `/botskill 75` - Adjust difficulty

**Test Cases**:
1. Load map successfully
2. Spawn player
3. Spawn bots
4. Player can move/look/shoot
5. Bots move and fight
6. Scoreboard updates
7. Game ends properly

**Success Criteria**: Playable bot match in browser

---

### Phase 9: Polish & Optimization (Week 10)
**Goal**: Production-ready quality

**Tasks**:
1. **Performance Profiling**
   - Target 60 FPS at 1080p
   - Minimize draw calls
   - Optimize VBO usage
   - Reduce state changes

2. **Browser Compatibility**
   - Test Chrome, Firefox, Edge, Safari
   - Fix WebGL compatibility issues
   - Handle different screen sizes

3. **UI/UX Improvements**
   - Loading progress indicator
   - Error handling
   - In-browser menu system
   - Fullscreen toggle

4. **Bug Fixes**
   - Crash handling
   - Memory leaks
   - Rendering glitches
   - Audio issues

**Success Criteria**: Stable, performant gameplay

---

## 📊 Timeline Summary

| Phase | Duration | Effort | Status |
|-------|----------|--------|--------|
| 1. Build Setup | 1 day | LOW | ✅ DONE |
| 2. Compilation | 3-5 days | MEDIUM | ⏳ NEXT |
| 3. Main Loop | 2-3 days | LOW | 🔜 TODO |
| 4. WebGL Rendering | 3 weeks | **HIGH** | 🔜 TODO |
| 5. Input | 3-5 days | MEDIUM | 🔜 TODO |
| 6. Audio | 1 week | MEDIUM | 🔜 TODO |
| 7. Assets | 3-5 days | MEDIUM | 🔜 TODO |
| 8. Bot Testing | 3-5 days | LOW | 🔜 TODO |
| 9. Polish | 1 week | MEDIUM | 🔜 TODO |
| **TOTAL** | **10 weeks** | | **10% DONE** |

## 🎯 Success Metrics

- ✅ Compiles to WebAssembly
- ✅ Loads in browser
- ✅ Renders game world
- ✅ Player can move/look/shoot
- ✅ Bots work (AI opponents)
- ✅ Audio plays
- ✅ 60 FPS at 1080p
- ✅ < 10 second load time
- ✅ < 512MB memory usage

## ⚠️ Known Challenges

### 1. OpenGL → WebGL (MAJOR)
**Difficulty**: HIGH (3-4 weeks)
**Reason**: Complete rendering pipeline rewrite
**Mitigation**: Convert incrementally, test each subsystem

### 2. Performance
**Difficulty**: MEDIUM (1-2 weeks tuning)
**Reason**: JavaScript overhead, WASM limitations
**Mitigation**: Optimize VBOs, reduce draw calls, profile extensively

### 3. Browser Compatibility
**Difficulty**: MEDIUM (1 week testing)
**Reason**: Different WebGL implementations
**Mitigation**: Test early and often, use WebGL compatibility layer

### 4. Asset Size
**Difficulty**: LOW (can optimize later)
**Reason**: Large game assets = slow loading
**Mitigation**: Preload essentials, lazy load extras, compression

## 🚀 Quick Start Commands

### Prerequisites
```bash
# Install Emscripten
git clone https://github.com/emscripten-core/emsdk.git
cd emsdk
./emsdk install latest
./emsdk activate latest
source ./emsdk_env.sh
```

### Build
```bash
cd /Users/ahmed/AssaultCube/AC_WASM/source/src
make -f Makefile.wasm wasm_client
```

### Test
```bash
cd /Users/ahmed/AssaultCube/AC_WASM
python3 -m http.server 8080
# Open: http://localhost:8080/ac_client_wasm.html
```

## 📚 Resources

- **Emscripten Docs**: https://emscripten.org/docs/
- **WebGL Tutorial**: https://webglfundamentals.org/
- **Web Audio**: https://developer.mozilla.org/en-US/docs/Web/API/Web_Audio_API
- **AssaultCube**: https://github.com/assaultcube/AC
- **Build Logs**: `source/src/build.log`

## 🎉 Next Action Items

**IMMEDIATE (Today)**:
1. Test first compilation: `make -f Makefile.wasm wasm_client`
2. Document all errors in `build.log`
3. Fix compilation errors systematically

**THIS WEEK**:
1. Get clean WASM compilation
2. Start main loop conversion
3. Begin WebGL shader infrastructure

**THIS MONTH**:
1. Complete WebGL rendering conversion
2. Add input handling
3. Get basic gameplay working

## 💡 Tips for Success

1. **Compile Often**: Catch errors early
2. **Test Incrementally**: Don't change everything at once
3. **Use Browser DevTools**: Console, WebGL inspector, profiler
4. **Keep Backups**: Git commits after each working state
5. **Read Emscripten Docs**: Many common issues documented
6. **Check Examples**: AssaultCube, Cube 2, Sauerbraten have similar architecture

## 🐛 Debugging

### Compilation Errors
```bash
# Save full build log
make -f Makefile.wasm clean
make -f Makefile.wasm wasm_client 2>&1 | tee build.log

# Search for specific errors
grep "error:" build.log
grep "undefined reference" build.log
```

### Runtime Errors
- Check browser console
- Enable ASSERTIONS: `-s ASSERTIONS=1`
- Use SAFE_HEAP for memory issues: `-s SAFE_HEAP=1`
- Check WebGL errors: `gl.getError()`

### Performance Issues
- Profile with Chrome DevTools
- Check draw call count
- Monitor memory usage
- Verify 60 FPS target

## 📞 Support

- **Build Issues**: Check WASM_BUILD.md
- **Emscripten Questions**: Official docs + forums
- **AssaultCube Questions**: GitHub issues, forums
- **General Help**: Stack Overflow, WebAssembly Discord

---

**Project Start**: 2025-11-04
**Current Status**: Phase 1 complete, ready for first compilation
**Next Milestone**: Successful WASM compilation
**Target Completion**: 10 weeks from start

**Let's make AssaultCube run in browsers! 🎮🌐**
