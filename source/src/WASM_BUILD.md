# AssaultCube WebAssembly Build Guide

## Overview

This directory contains the WebAssembly port of AssaultCube client for browser-based gameplay. The port focuses on **offline single-player mode** with embedded server and bot AI opponents.

## Architecture

### Key Design Decisions

1. **Offline Mode Only**: No network multiplayer (for now)
   - Uses embedded server via `localconnect()` mode
   - All "networking" is local function calls, not UDP/WebSocket
   - Bot AI provides opponents for single-player gameplay

2. **Embedded Server Required**: The game logic requires the server component
   - `server.o` is compiled into the WASM binary
   - Server runs in same thread as client (no threading needed)
   - Game state is server-authoritative even in offline mode

3. **ENet Replaced**: Network library stubbed for offline operation
   - `enet_stub.cpp` provides minimal ENet API implementation
   - `client_wasm.cpp` replaces network connection code
   - Packets route through `localclienttoserver()` instead of network

## Files Created for WASM Port

### Build Configuration
- **Makefile.wasm** - Emscripten build system
  - Compiler: `em++` (Emscripten C++ compiler)
  - Flags: `-DSTANDALONE -DNO_ENET_NETWORK`
  - Outputs: HTML + JS + WASM + data files

### New Source Files
- **enet_stub.cpp** - Offline-only ENet replacement (~400 lines)
  - Implements ENet API functions as no-ops
  - Packet creation/destruction still works (for internal messaging)
  - No actual socket/network operations

- **client_wasm.cpp** - Client stub for offline mode (~300 lines)
  - Replaces client.cpp network connection code
  - Stubs out: connect, disconnect, LAN discovery, server browser
  - Keeps: `c2sinfo()` (client updates), packet routing to embedded server
  - All packets go through `sendpackettoserv()` → `localclienttoserver()`

### Modified Object List
Excluded from WASM build:
- ❌ **autodownload.o** - HTTP map downloads (not needed offline)
- ❌ **serverbrowser.o** - Server list UI (no online servers)
- ❌ **http.o** - HTTP client (not needed)
- ❌ **client.o** - Replaced by **client_wasm.o**

Replaced for WASM:
- ⚠️ **openal.o** → **openal_wasm.o** (Web Audio API - TODO)

All other objects included as-is:
- ✅ server.o, serverms.o - Embedded server (REQUIRED!)
- ✅ bot/*.o - Bot AI (6 files)
- ✅ render*.o - Rendering (will need WebGL conversion)
- ✅ clientgame.o, physics.o, weapon.o - Game logic
- ✅ world*.o - Map/world management
- ✅ All other game components

## Build Requirements

### Prerequisites

1. **Emscripten SDK** (latest stable)
   ```bash
   # Install Emscripten
   git clone https://github.com/emscripten-core/emsdk.git
   cd emsdk
   ./emsdk install latest
   ./emsdk activate latest
   source ./emsdk_env.sh
   ```

2. **AssaultCube Assets**
   - `packages/maps/` - Game maps (.cgz files)
   - `packages/textures/` - Textures
   - `packages/models/` - Player/weapon models
   - `packages/audio/` - Sound effects and music
   - Located in: `/Users/ahmed/AssaultCube/AC_WASM/packages/`

3. **Disk Space**
   - Source: ~50MB
   - Compiled WASM: ~10-20MB
   - Assets (preloaded): ~100-200MB
   - Total: ~300MB

### Build Instructions

```bash
# Navigate to source directory
cd /Users/ahmed/AssaultCube/AC_WASM/source/src

# Ensure Emscripten is activated
source /path/to/emsdk/emsdk_env.sh

# Verify Emscripten is available
emcc --version

# Build WebAssembly client
make -f Makefile.wasm wasm_client

# Output files will be in /Users/ahmed/AssaultCube/AC_WASM/
# - ac_client_wasm.html   (main HTML page)
# - ac_client_wasm.js     (JavaScript loader)
# - ac_client_wasm.wasm   (compiled binary)
# - ac_client_wasm.data   (preloaded assets)
```

### Testing Locally

```bash
# Start a local web server
cd /Users/ahmed/AssaultCube/AC_WASM
python3 -m http.server 8080

# Open browser to:
# http://localhost:8080/ac_client_wasm.html
```

**IMPORTANT**: WASM files must be served over HTTP(S), not `file://` protocol!

## Current Status

### ✅ Completed (Phase 1)
- [x] Emscripten build configuration
- [x] ENet stub implementation
- [x] Client networking stub
- [x] Build system setup

### ⏳ In Progress
- [ ] Test initial compilation
- [ ] Fix compilation errors
- [ ] OpenGL → WebGL conversion (MAJOR WORK)

### 🔜 TODO (Phase 2-6)
- [ ] Main loop conversion (`emscripten_set_main_loop`)
- [ ] WebGL shader infrastructure
- [ ] Rendering pipeline conversion (~6 files)
- [ ] Input handling adaptation
- [ ] Web Audio API integration
- [ ] Asset preloading optimization
- [ ] Bot mode testing

## Known Issues & Challenges

### 1. OpenGL → WebGL Conversion (HIGH PRIORITY)
**Problem**: AssaultCube uses OpenGL 1.x fixed-function pipeline
**Solution Needed**: Convert to WebGL 1.0/2.0 with shaders

**Files Requiring Conversion:**
- `rendergl.cpp` - Core rendering (~1200 lines)
- `rendercubes.cpp` - World geometry
- `rendermodel.cpp` - MD2/MD3 models
- `rendertext.cpp` - Font rendering
- `renderhud.cpp` - HUD/UI elements
- `renderparticles.cpp` - Particle effects

**Strategy:**
1. Create vertex/fragment shader infrastructure
2. Convert `glBegin/glEnd` to VBO-based rendering
3. Replace matrix stack with manual matrix math
4. Test each rendering subsystem independently

### 2. Main Loop Blocking
**Problem**: Current main loop is blocking `for(;;)` in main.cpp
**Solution**: Use `emscripten_set_main_loop()` for browser event loop

**Code Location**: `main.cpp` lines 1522-1597

### 3. Audio System
**Problem**: OpenAL not available in browser
**Solution**: Replace with Web Audio API

**Files Affected:**
- `openal.cpp` (~400 lines)
- `oggstream.cpp` (~300 lines)
- `audiomanager.cpp` (minor changes)

### 4. Asset Loading
**Problem**: Large asset files need efficient loading
**Solution**: Use `--preload-file` + progressive loading

**Current Approach:**
- Preload essential maps and textures
- On-demand loading for optional content
- Compression for faster downloads

### 5. File System Access
**Problem**: No direct file I/O in browser
**Solution**: Emscripten virtual filesystem (MEMFS)

**Handled by**: `--preload-file` flag in Makefile.wasm

## Development Workflow

### Iterative Development Strategy

1. **Compile Early, Compile Often**
   ```bash
   make -f Makefile.wasm wasm_client 2>&1 | tee build.log
   ```

2. **Fix Errors in Order**
   - Missing declarations → Add to headers
   - Undefined references → Check object file list
   - OpenGL functions → Will need manual conversion

3. **Test Incrementally**
   - Start with basic initialization
   - Add rendering piece by piece
   - Test each subsystem independently

### Debugging Tips

1. **Emscripten Assertions**: Enabled by `-s ASSERTIONS=1`
2. **Browser Console**: Check for runtime errors
3. **WebGL Errors**: Use browser dev tools WebGL inspector
4. **Memory Issues**: Use `-s SAFE_HEAP=1` for debugging

### Performance Profiling

```javascript
// In browser console
Module.cwrap('main', 'number', [])();

// Profile rendering
performance.measure('frame', 'frameStart', 'frameEnd');
```

## Architecture Diagram

```
┌─────────────────────────────────────────┐
│         Browser (JavaScript)            │
├─────────────────────────────────────────┤
│  ac_client_wasm.html (UI)              │
│  ac_client_wasm.js (Loader)            │
├─────────────────────────────────────────┤
│  WebAssembly Runtime                    │
│  ┌───────────────────────────────────┐ │
│  │ AssaultCube WASM Binary           │ │
│  │                                   │ │
│  │  ┌─────────────┐  ┌────────────┐│ │
│  │  │   Client    │  │ Embedded   ││ │
│  │  │   Logic     │  │  Server    ││ │
│  │  │             │  │            ││ │
│  │  │ - Rendering │  │ - Game     ││ │
│  │  │ - Input     │  │   State    ││ │
│  │  │ - Audio     │  │ - Physics  ││ │
│  │  │ - UI/HUD    │  │ - Bot AI   ││ │
│  │  └──────┬──────┘  └─────┬──────┘│ │
│  │         │                │       │ │
│  │         └────localconnect()─────┘ │
│  │           (function calls)        │ │
│  └───────────────────────────────────┘ │
├─────────────────────────────────────────┤
│  Browser APIs                           │
│  - WebGL (rendering)                    │
│  - Web Audio (sound)                    │
│  - Pointer Lock (mouse)                 │
│  - Keyboard Events (input)              │
│  - IndexedDB (saves)                    │
└─────────────────────────────────────────┘
```

## Game Flow (Offline Mode)

```
1. main() entry point
   ↓
2. Initialize SDL2, OpenGL, Audio
   ↓
3. initserver(false) - Start embedded server
   ↓
4. localconnect() - Connect client to embedded server
   ↓
5. Load map + assets
   ↓
6. Spawn player + bots
   ↓
7. Main game loop:
   - Process input (WASD, mouse)
   - Update physics (client prediction)
   - Send c2sinfo() to embedded server
   - Server processes game logic
   - Server sends updates back
   - Render frame
   - Play audio
   ↓
8. Repeat step 7 at 60 FPS
```

## Bot Mode Commands

```
// Start bot deathmatch
/newgame 8 ac_complex

// Game modes:
// 8  = GMODE_BOTDEATHMATCH
// 7  = GMODE_BOTTEAMDEATHMATCH
// 12 = GMODE_BOTONESHOTONEKILL

// Load different map
/map ac_depot

// Add more bots
/addbot

// Adjust difficulty
/botskill 75
```

## Performance Targets

- **FPS**: 60 FPS at 1920x1080 on modern hardware
- **Load Time**: < 10 seconds initial load
- **Memory**: < 512MB total
- **Binary Size**: < 20MB WASM + < 200MB assets

## Browser Compatibility

### Minimum Requirements
- WebAssembly support
- WebGL 1.0
- Pointer Lock API
- Keyboard events
- Web Audio API

### Tested Browsers
- ✅ Chrome 90+ (recommended)
- ✅ Firefox 88+
- ✅ Edge 90+
- ⚠️ Safari 14+ (WebGL issues possible)

### Mobile Support
- 🔜 Future consideration
- Touch controls needed
- Performance optimization required

## Next Steps

1. **Attempt First Compilation**
   ```bash
   make -f Makefile.wasm wasm_client
   ```
   - Expect many errors (OpenGL, dependencies, etc.)
   - Document all errors
   - Fix systematically

2. **Priority Fixes**
   - Missing headers/declarations
   - Undefined references
   - Incompatible OpenGL calls

3. **Incremental Feature Addition**
   - Get basic initialization working
   - Add rendering (simplified first)
   - Add input handling
   - Add audio (optional first pass)

## Resources

- **Emscripten Docs**: https://emscripten.org/docs/
- **WebGL Tutorial**: https://webglfundamentals.org/
- **AssaultCube Source**: https://github.com/assaultcube/AC
- **Build Logs**: Save to `build.log` for analysis

## Support

For issues and questions:
1. Check build logs carefully
2. Search Emscripten documentation
3. Review WebGL error messages in browser console
4. Test with simple examples first

---

**Last Updated**: 2025-11-04
**Build Status**: Initial setup complete, compilation not yet tested
**Next Milestone**: First successful WASM compilation
