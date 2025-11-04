// client_wasm.cpp - Offline client stub for AssaultCube WebAssembly
// Replaces network connection code from client.cpp
// For offline/local play only using embedded server via localconnect()

#include "cube.h"
#include "bot/bot.h"

// Global networking state (all NULL/offline in WASM)
ENetHost *clienthost = NULL;
ENetPeer *curpeer = NULL, *connpeer = NULL;
int connmillis = 0, connattempts = 0, discmillis = 0;

// Connection state
VAR(connected, 1, 0, 0);
SVAR(curdemofile, "n/a");

// Client configuration
string clientpassword = "";
int connectrole = CR_DEFAULT;
bool modprotocol = false;
bool sendmapidenttoserver = false;
bool sv_pos = true;

// Get local client number
int getclientnum() {
    return player1 ? player1->clientnum : -1;
}

// Check if in multiplayer mode (always false in offline WASM)
bool multiplayer(const char *op)
{
    // In offline mode, we're never in multiplayer
    return false;
}

// Check if edit toggle is allowed (always true in offline)
bool allowedittoggle()
{
    // Edit mode always allowed in offline
    return true;
}

// Throttle configuration (no-op in offline)
VARF(throttle_interval, 0, 5, 30, {});
VARF(throttle_accel,    0, 2, 32, {});
VARF(throttle_decel,    0, 2, 32, {});

void throttle()
{
    // No throttling needed in offline mode
}

// Connection functions (all stubbed for offline)
void abortconnect()
{
    conoutf("\\f3Offline mode: network connections disabled");
}

void connectserv_(const char *servername, int serverport, const char *password, int role)
{
    conoutf("\\f3Cannot connect to servers in offline WebAssembly mode");
    conoutf("\\f2Use \\f1/newgame \\f2or \\f1/map <mapname> \\f2to start");
}

void connectserv(char *servername, int *serverport, char *password)
{
    connectserv_(servername, serverport ? *serverport : 0, password, CR_DEFAULT);
}
COMMANDN(connect, connectserv, "sis");

void connectadmin(char *servername, int *serverport, char *password)
{
    conoutf("\\f3Admin connections not available in offline mode");
}
COMMAND(connectadmin, "sis");

void lanconnect()
{
    conoutf("\\f3LAN connections not available in offline WebAssembly mode");
}
COMMAND(lanconnect, "");

void modconnectserv(char *servername, int *serverport, char *password)
{
    conoutf("\\f3Mod connections not available in offline mode");
}
COMMANDN(modconnect, modconnectserv, "sis");

void modconnectadmin(char *servername, int *serverport, char *password)
{
    conoutf("\\f3Mod admin connections not available in offline mode");
}
COMMANDN(modconnectadmin, modconnectadmin, "sis");

// Disconnect (no-op in offline)
void disconnect(int onlyclean, int async)
{
    if(curpeer || connpeer)
    {
        conoutf("disconnecting...");
        curpeer = NULL;
        connpeer = NULL;
    }

    // Still call local disconnect to clean up embedded server
    extern void localdisconnect();
    localdisconnect();
}

// Send packet to server - always use local mode
void sendpackettoserv(int chan, ENetPacket *packet)
{
    // In offline mode, always route to local embedded server
    extern void localclienttoserver(int chan, ENetPacket *packet);
    localclienttoserver(chan, packet);
}

// Keep-alive (no-op in offline)
void c2skeepalive()
{
    // No network to keep alive
}

// Client to server info packet
static int lastupdate = -1000, lastping = 0;

void c2sinfo(playerent *d)
{
    if(d->clientnum < 0) return; // No client number yet
    if(totalmillis - lastupdate < 40) return; // 25fps update rate

    // Build position update packet
    if(d->state == CS_ALIVE || d->state == CS_EDITING)
    {
        ASSERT(!(d->crouching && d->onladder));
        ASSERT(!(d->move < -1 || d->move > 1 || d->strafe < -1 || d->strafe > 1));

        packetbuf q(100);
        int cn = d->clientnum,
            x = (int)(d->o.x*DMF + 0.5f),
            y = (int)(d->o.y*DMF + 0.5f),
            z = (int)floorf((d->o.z - d->eyeheight)*DMF + 0.5f),
            zsign = z < 0 ? 1 : 0,
            ya = encodeyaw(d->yaw),
            pi = encodepitch(d->pitch),
            dx = (int)floorf(d->vel.x*DVELF + 0.5f),
            dy = (int)floorf(d->vel.y*DVELF + 0.5f),
            dz = (int)floorf(d->vel.z*DVELF + 0.5f);

        int f = (d->strafe + 4 + d->move * 3 + (d->onladder ? 9 : 0) + (d->crouching ? 18 : 0))
                | (((int)d->scoping)<<5) | ((d->lifesequence&1)<<6)
                | (((int)d->onfloor)<<7) | (((int)d->jumpd)<<8)
                | (((int)(dx||dy||dz))<<9) | (zsign << 10);

        int usefactor = sfactor < 7 ? 7 : sfactor;
        if(zsign) z = -z;

        // Use compact position packet format
        if(cn >= 0 && cn < 32 &&
           usefactor <= 7 + 3 &&
           !((x | y) & ~((1 << (usefactor + 4)) - 1)) &&
           z >= -2047 && z <= 2047 &&
           dx >= -8 && dx <= 7 &&
           dy >= -8 && dy <= 7 &&
           dz >= -8 && dz <= 7)
        {
            bitbuf<packetbuf> b(q);
            putint(q, SV_POSC + usefactor - 7);
            b.putbits(5, cn);
            b.putbits(usefactor + 4, x);
            b.putbits(usefactor + 4, y);
            b.putbits(YAWBITS, ya);
            b.putbits(PITCHBITS, pi);
            b.putbits(FLAGBITS, f);
            if(f & (1 << 9)) // has velocity
            {
                b.putbits(4, dx + 8);
                b.putbits(4, dy + 8);
                b.putbits(4, dz + 8);
            }
            int s = (b.rembits() - 1 + 8) % 8;
            if(s < 3) s += 8;
            if(z >= (1 << s)) s = 11;
            b.putbits(1, s == 11 ? 1 : 0);
            b.putbits(s, z);
        }
        else // classic position packet
        {
            putint(q, SV_POS);
            putint(q, d->clientnum);
            putuint(q, x);
            putuint(q, y);
            putuint(q, z);
            putuintn(q, (ya << (uint64_t)(FLAGBITS + PITCHBITS)) | (pi << FLAGBITS) | f,
                     (YAWBITS + PITCHBITS + FLAGBITS + 7) / 8);
            if(f & (1<<9))
            {
                putint(q, dx);
                putint(q, dy);
                putint(q, dz);
            }
        }

        sendpackettoserv(0, q.finalize());
        d->jumpd = false;
    }

    // Send other messages (chat, commands, etc)
    extern vector<uchar> messages;
    if(sendmapidenttoserver || messages.length() || totalmillis - lastping > 250)
    {
        packetbuf p(MAXTRANS);

        if(sendmapidenttoserver)
        {
            p.reliable();
            putint(p, SV_MAPIDENT);
            extern int maploaded;
            extern header hdr;
            putint(p, maploaded);
            putint(p, hdr.maprevision);
            sendmapidenttoserver = false;
        }

        // Send queued messages
        if(messages.length())
        {
            p.reliable();
            int i = 0;
            while(i < messages.length())
            {
                int len = messages[i] | ((messages[i+1]&0x7F)<<8);
                p.put(&messages[i+2], len);
                i += 2 + len;
            }
            messages.setsize(0);
        }

        // Send ping
        if(totalmillis - lastping > 250)
        {
            putint(p, SV_PING);
            putint(p, totalmillis);
            lastping = totalmillis;
        }

        sendpackettoserv(1, p.finalize());
    }

    lastupdate = totalmillis;
}

// Get server info (stub)
void gets2c()
{
    // In offline mode, server-to-client is handled via localservertoclient()
    // No network polling needed
}

// Flush client (no-op)
void flushclient()
{
    // Nothing to flush in offline mode
}

// Note: initclient() is already defined in clientgame.cpp
// We just add offline mode initialization there instead

// Cleanup client
void cleanupnetwork()
{
    // Nothing to clean up in offline mode
}

// Demo recording (stubbed for offline)
void recorddemo_stub() { conoutf("\\f3Demo recording not available in offline mode"); }
COMMAND(recorddemo_stub, "");

void stopdemo_stub() { conoutf("\\f3Demo recording not available in offline mode"); }
COMMAND(stopdemo_stub, "");

void cleardemos_stub() { conoutf("\\f3Demo management not available in offline mode"); }
COMMAND(cleardemos_stub, "");

// Server info display (offline version)
void serverinfostring(char *dst)
{
    formatstring(dst)("\\f0offline mode \\f2(local embedded server)");
}

// Message collection system (from client.cpp)
vector<uchar> messages;

void addmsg(int type, const char *fmt, ...)
{
    static uchar buf[MAXTRANS];
    ucharbuf p(buf, MAXTRANS);
    putint(p, type);
    int numi = 1, nums = 0;
    bool reliable = false;
    if(fmt)
    {
        va_list args;
        va_start(args, fmt);
        while(*fmt) switch(*fmt++)
        {
            case 'r': reliable = true; break;
            case 'v':
            {
                int n = va_arg(args, int);
                int *v = va_arg(args, int *);
                loopi(n) putint(p, v[i]);
                numi += n;
                break;
            }

            case 'i':
            {
                int n = isdigit(*fmt) ? *fmt++-'0' : 1;
                loopi(n) putint(p, va_arg(args, int));
                numi += n;
                break;
            }
            case 's':
            {
                const char *t = va_arg(args, const char *);
                if(t) sendstring(t, p);
                nums++;
                break;
            }
        }
        va_end(args);
    }
    int num = nums?nums:numi, msgsize = msgsizelookup(type);
    if(msgsize && num!=msgsize) { conoutf("inconsistent msg size for %d (%d != %d)", type, num, msgsize); return; }
    int len = p.length();
    messages.add(len&0xFF);
    messages.add((len>>8)|(reliable ? 0x80 : 0));
    loopi(len) messages.add(buf[i]);
}

void toserver(char *text)
{
    conoutf("%s", text); // Just echo in offline mode, no server to send to
}

serverinfo *getconnectedserverinfo()
{
    static serverinfo offline_server;
    copystring(offline_server.name, "offline");
    copystring(offline_server.description, "Offline Mode - Local Server");
    copystring(offline_server.map, "unknown");
    offline_server.mode = 0;
    offline_server.numplayers = 1;
    offline_server.maxclients = 1;
    offline_server.ping = 0;
    return &offline_server;
}

// Note: alerr is defined in openal_wasm.cpp

// Additional missing functions from client.cpp

// Map security check (stub for offline)
bool securemapcheck(const char *mapname, bool msg)
{
    // In offline mode, all maps are considered safe
    return true;
}

// Demo path (offline mode)
const char *demosubpath = "demos";

// Download flag (offline mode - no downloading)
bool canceldownloads = false;

void getmap(char *name, char *url)
{
    conoutf("\\f3Map downloads not available in offline mode");
}

// Connection functions (stubbed)
void trydisconnect()
{
    // Already offline, nothing to disconnect
}

void sendintro()
{
    // Intro already sent via localconnect
}

// Server configuration functions (not needed in offline mode)
void writeservercfg()
{
    // Offline mode: no server config to write
}

void writepcksourcecfg()
{
    // Offline mode: no package source config to write
}

void cleanupclient()
{
    // Minimal cleanup for offline mode
    // Most cleanup happens in main destructor sequence
}

// Server browser functions (disabled in offline mode)
void refreshservers(void* menu, bool init)
{
    // Server browser not available in offline mode
    conoutf("\\f3Server browser not available in offline mode");
}

bool serverskey(void* menu, int code, bool isdown)
{
    // Server browser keyboard handling not available
    return false;
}

// Global server menu stub
struct gmenu;
gmenu *servmenu = NULL;

// URL parser implementation for offline mode
void urlparse::set(const char *url)
{
    // URL parsing not needed in offline mode
    conoutf("\\f3URL parsing not available in offline WASM mode: %s", url ? url : "(null)");
}

// Additional menu stubs for server browser/search
struct gmenu;
gmenu *searchmenu = NULL;
gmenu *serverinfomenu = NULL;

bool serverinfokey(void* menu, int code, bool isdown)
{
    // Server info display not available in offline mode
    return false;
}

// Auto-download stubs (not available in offline mode)
void setupautodownload()
{
    // HTTP auto-download not available in offline WASM mode
}

void pollautodownloadresponse()
{
    // No downloads to poll in offline mode
}

// Master server control variable (already declared in cube.h as extern int)
// We just need to define it here
int msctrl = 0;

// Autodownload flag (declared in protos.h as extern int)
// 0 = no download in progress (offline mode always 0)
int autodownload = 0;

// Package/content requirement check (offline mode)
bool requirepackage(int type, const char *name, const char *source)
{
    // Package management not available in offline WASM mode
    conoutf("\\f3Package system not available in offline mode: %s", name ? name : "(null)");
    return false; // Indicate package not available in offline mode
}

// Network resolver (offline mode - always fails)
bool resolverwait(const char *name, ENetAddress *address)
{
    // DNS resolution not available in offline mode
    return false;
}

// Connect with timeout (offline mode - always fails)
int connectwithtimeout(int socket, const char *hostname, ENetAddress &address)
{
    // TCP connections not available in offline mode
    return -1; // Return error code (connection failed)
}

// Download packages function (offline mode - always disabled)
int downloadpackages(bool force)
{
    // Package downloading not available in offline WASM mode
    conoutf("\\f3Package downloads not available in offline mode");
    return 0; // Return 0 to indicate no packages downloaded
}

// ============================================================================
// MISSING COMMANDS FROM EXCLUDED FILES (serverbrowser.cpp, autodownload.cpp)
// ============================================================================
// These commands are called by config files but don't work in offline mode
// We stub them out to prevent "unknown command" errors and runtime crashes

// Secure maps management (from client.cpp lines 600-601)
vector<char *> securemaps;

COMMANDF(resetsecuremaps, "", () {
    securemaps.deletearrays();
});

COMMANDF(securemap, "s", (char *map) {
    if(map) securemaps.add(newstring(map));
});

// Favorite categories (from serverbrowser.cpp line 949-950)
void addfavcategory(char *name)
{
    // Favorite categories not available in offline mode
    // Just silently ignore to prevent config file errors
}
COMMAND(addfavcategory, "s");

void listfavcats()
{
    // No favorite categories in offline mode
}
COMMAND(listfavcats, "");

// Package server management (from autodownload.cpp line 52)
void addpckserver(char *hostname, char *port)
{
    // Package servers not available in offline mode
    // Silently ignore config file entries
}
COMMAND(addpckserver, "ss");

// Search nickname (from serverbrowser.cpp line 736)
void searchnickname(char *name)
{
    // Server search not available in offline mode
}
COMMAND(searchnickname, "s");
