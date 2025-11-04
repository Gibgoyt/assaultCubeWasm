// OpenAL stub for AssaultCube WebAssembly
// Provides minimal audio functionality using Web Audio API stubs
// Full Web Audio implementation will come in Phase 6

#include "cube.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

// Include OpenAL headers if available on Emscripten
#ifdef __EMSCRIPTEN__
#include <AL/al.h>
#include <AL/alc.h>
#else
// Define OpenAL types for stub compatibility (non-Emscripten builds)
typedef unsigned int ALuint;
typedef int ALint;
typedef int ALsizei;
typedef unsigned char ALboolean;
typedef float ALfloat;
typedef int ALenum;

#define AL_TRUE 1
#define AL_FALSE 0
#define AL_NONE 0
#define AL_PLAYING 0x1012
#define AL_PAUSED 0x1013
#define AL_STOPPED 0x1014
#define AL_INITIAL 0x1011

#define AL_POSITION 0x1004
#define AL_VELOCITY 0x1006
#define AL_GAIN 0x100A
#define AL_LOOPING 0x1007
#define AL_BUFFER 0x1009
#define AL_SOURCE_RELATIVE 0x202
#define AL_SOURCE_STATE 0x1010
#define AL_SEC_OFFSET 0x1024
#define AL_PITCH 0x1003
#define AL_REFERENCE_DISTANCE 0x1020
#define AL_ROLLOFF_FACTOR 0x1021
#define AL_MAX_DISTANCE 0x1023
#define AL_BUFFERS_QUEUED 0x1015
#define AL_BUFFERS_PROCESSED 0x1016

// OpenAL error codes
#define AL_NO_ERROR 0
#define AL_INVALID_NAME 0xA001
#define AL_INVALID_ENUM 0xA002
#define AL_INVALID_VALUE 0xA003
#define AL_INVALID_OPERATION 0xA004
#define AL_OUT_OF_MEMORY 0xA005
#endif // __EMSCRIPTEN__

// Note: OpenAL functions are provided by Emscripten's OpenAL stub
// We only need to implement the AssaultCube C++ wrapper classes

// AssaultCube source class implementation for WASM
// Variables from openal.cpp
#define DEBUGCOND (audiodebug==1)

int al_referencedistance = 400;
int al_rollofffactor = 100;

// source class implementation
source::source() : id(0), owner(NULL), locked(false), valid(false), priority(SP_NORMAL)
{
    valid = generate();
    ASSERT(!valid || alIsSource(id));
}

source::~source()
{
    if(valid) delete_();
}

void source::lock()
{
    locked = true;
    DEBUG("source locked, " << lastmillis);
}

void source::unlock()
{
    locked = false;
    owner = NULL;
    stop();
    buffer(0);
    DEBUG("source unlocked, " << lastmillis);
}

void source::reset()
{
    ASSERT(alIsSource(id));
    owner = NULL;
    locked = false;
    priority = SP_NORMAL;

    stop();
    buffer(0);
    pitch(1.0f);
    gain(1.0f);
    looping(false);
    position(0.0f, 0.0f, 0.0f);
    velocity(0.0f, 0.0f, 0.0f);
    sourcerelative(false);
}

void source::init(sourceowner *o)
{
    owner = o;
}

void source::onreassign()
{
    ASSERT(owner);
    owner->onsourcereassign(this);
}

bool source::generate()
{
    alGenSources(1, &id);
    return alGetError() == AL_NO_ERROR;
}

bool source::delete_()
{
    alDeleteSources(1, &id);
    return alGetError() == AL_NO_ERROR;
}

bool source::buffer(ALuint buf_id)
{
    alSourcei(id, AL_BUFFER, buf_id);
    return alGetError() == AL_NO_ERROR;
}

bool source::looping(bool enable)
{
    alSourcei(id, AL_LOOPING, enable ? AL_TRUE : AL_FALSE);
    return alGetError() == AL_NO_ERROR;
}

bool source::queuebuffers(ALsizei n, const ALuint *buffer_ids)
{
    alSourceQueueBuffers(id, n, buffer_ids);
    return alGetError() == AL_NO_ERROR;
}

bool source::unqueueallbuffers()
{
    ALint queued = 0;
    alGetSourcei(id, AL_BUFFERS_QUEUED, &queued);
    if(queued > 0)
    {
        ALuint *buffers = new ALuint[queued];
        alSourceUnqueueBuffers(id, queued, buffers);
        delete[] buffers;
    }
    return alGetError() == AL_NO_ERROR;
}

bool source::gain(float g)
{
    alSourcef(id, AL_GAIN, g);
    return alGetError() == AL_NO_ERROR;
}

bool source::pitch(float p)
{
    alSourcef(id, AL_PITCH, p);
    return alGetError() == AL_NO_ERROR;
}

bool source::position(const vec &pos)
{
    return position(pos.x, pos.y, pos.z);
}

bool source::position(float x, float y, float z)
{
    alSource3f(id, AL_POSITION, x, y, z);
    return alGetError() == AL_NO_ERROR;
}

bool source::velocity(float x, float y, float z)
{
    alSource3f(id, AL_VELOCITY, x, y, z);
    return alGetError() == AL_NO_ERROR;
}

vec source::position()
{
    vec pos;
    alGetSource3f(id, AL_POSITION, &pos.x, &pos.y, &pos.z);
    return pos;
}

bool source::sourcerelative(bool enable)
{
    alSourcei(id, AL_SOURCE_RELATIVE, enable ? AL_TRUE : AL_FALSE);
    return alGetError() == AL_NO_ERROR;
}

int source::state()
{
    ALint state;
    alGetSourcei(id, AL_SOURCE_STATE, &state);
    return state;
}

bool source::secoffset(float secs)
{
    alSourcef(id, AL_SEC_OFFSET, secs);
    return alGetError() == AL_NO_ERROR;
}

float source::secoffset()
{
    ALfloat secs;
    alGetSourcef(id, AL_SEC_OFFSET, &secs);
    return secs;
}

bool source::playing()
{
    return state() == AL_PLAYING;
}

bool source::play()
{
    alSourcePlay(id);
    return alGetError() == AL_NO_ERROR;
}

bool source::stop()
{
    alSourceStop(id);
    return alGetError() == AL_NO_ERROR;
}

bool source::rewind()
{
    alSourceRewind(id);
    return alGetError() == AL_NO_ERROR;
}

void source::printposition()
{
    vec pos = position();
    conoutf("source position: %f %f %f", pos.x, pos.y, pos.z);
}

// sbuffer class implementation
sbuffer::sbuffer() : id(0), name(NULL) {}

sbuffer::~sbuffer()
{
    unload();
}

bool sbuffer::load(bool trydl)
{
    // Stub - would load audio file
    alGenBuffers(1, &id);
    return alGetError() == AL_NO_ERROR;
}

void sbuffer::unload()
{
    if(id)
    {
        alDeleteBuffers(1, &id);
        id = 0;
    }
}

// Note: conoutf is defined in console.cpp, no need to redefine it here

// bufferhashtable implementation
bufferhashtable::~bufferhashtable() {}

sbuffer *bufferhashtable::find(const char *name)
{
    sbuffer *b = access(name);
    if(!b)
    {
        name = newstring(name);
        b = &(*this)[name];
        b->name = name;
    }
    return b;
}

// OpenAL error handling (note: alerr is now in client_wasm.cpp)
void alclearerr()
{
    alGetError();
}

bool alerr(bool msg, int line, const char *s, ...)
{
    ALenum er = alGetError();
    if(er && msg)
    {
        char buf[512];
        va_list args;
        va_start(args, s);
        vsnprintf(buf, sizeof(buf), s, args);
        va_end(args);
        conoutf("OpenAL error (%d): %s", er, buf);
        return true;
    }
    return er != AL_NO_ERROR;
}
