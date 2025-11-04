// ENet stub for AssaultCube WebAssembly offline mode
// This replaces ENet networking with offline-only stubs
// The game will use localconnect() mode exclusively

#include "cube.h"

// Note: ENet types are already defined by including enet/enet.h via cube.h
// We just need to provide stub implementations of the functions

// External declarations
extern void localclienttoserver(int chan, ENetPacket *packet);
extern void localservertoclient(int chan, ENetPacket *packet);

// Global stubs
static bool enet_initialized = false;

// Initialize ENet (stub)
extern "C" int enet_initialize(void) {
    if (enet_initialized) return 0;

    conoutf("ENet stub: Offline mode - networking disabled");
    enet_initialized = true;
    return 0;
}

// Deinitialize ENet (stub)
extern "C" void enet_deinitialize(void) {
    enet_initialized = false;
}

// Create host (stub - returns dummy pointer)
extern "C" ENetHost *enet_host_create(
    const ENetAddress *address,
    size_t peerCount,
    size_t channelLimit,
    uint32_t incomingBandwidth,
    uint32_t outgoingBandwidth)
{
    // Return a dummy non-null pointer to indicate success
    // We never actually use this in offline mode
    static ENetHost dummy_host;
    return &dummy_host;
}

// Destroy host (stub)
extern "C" void enet_host_destroy(ENetHost *host) {
    // Nothing to do in offline mode
}

// Connect to peer (stub)
extern "C" ENetPeer *enet_host_connect(
    ENetHost *host,
    const ENetAddress *address,
    size_t channelCount,
    uint32_t data)
{
    // In offline mode, we use localconnect() instead
    // Return NULL to indicate no network connection
    return NULL;
}

// Service host (stub)
extern "C" int enet_host_service(
    ENetHost *host,
    ENetEvent *event,
    uint32_t timeout)
{
    // No network events in offline mode
    return 0;
}

// Send packet to peer (stub)
extern "C" int enet_peer_send(
    ENetPeer *peer,
    uint8_t channelID,
    ENetPacket *packet)
{
    // In offline mode, this should never be called
    // All packets go through localclienttoserver()
    conoutf("Warning: enet_peer_send called in offline mode");
    enet_packet_destroy(packet);
    return -1;
}

// Create packet
extern "C" ENetPacket *enet_packet_create(
    const void *data,
    size_t dataLength,
    uint32_t flags)
{
    ENetPacket *packet = (ENetPacket *)malloc(sizeof(ENetPacket));
    if (!packet) return NULL;

    packet->data = (uint8_t *)malloc(dataLength);
    if (!packet->data) {
        free(packet);
        return NULL;
    }

    if (data) {
        memcpy(packet->data, data, dataLength);
    }

    packet->dataLength = dataLength;
    packet->flags = flags;
    packet->referenceCount = 1;
    // Note: userData field may not exist in all ENet versions

    return packet;
}

// Destroy packet
extern "C" void enet_packet_destroy(ENetPacket *packet) {
    if (!packet) return;

    if (packet->data) {
        free(packet->data);
        packet->data = NULL;
    }

    free(packet);
}

// Flush host (stub)
extern "C" void enet_host_flush(ENetHost *host) {
    // Nothing to flush in offline mode
}

// Disconnect peer (stub)
extern "C" void enet_peer_disconnect(ENetPeer *peer, uint32_t data) {
    // No network connection to disconnect
}

// Disconnect peer now (stub)
extern "C" void enet_peer_disconnect_now(ENetPeer *peer, uint32_t data) {
    // No network connection to disconnect
}

// Disconnect peer later (stub)
extern "C" void enet_peer_disconnect_later(ENetPeer *peer, uint32_t data) {
    // No network connection to disconnect
}

// Reset peer (stub)
extern "C" void enet_peer_reset(ENetPeer *peer) {
    // Nothing to reset
}

// Set peer timeout (stub)
extern "C" void enet_peer_timeout(
    ENetPeer *peer,
    uint32_t timeoutLimit,
    uint32_t timeoutMinimum,
    uint32_t timeoutMaximum)
{
    // No peer to configure
}

// Get address info (stub)
extern "C" int enet_address_set_host(ENetAddress *address, const char *hostName) {
    // Can't resolve addresses in offline mode
    return -1;
}

// Get address from hostname (stub)
extern "C" int enet_address_get_host(
    const ENetAddress *address,
    char *hostName,
    size_t nameLength)
{
    // No addresses in offline mode
    return -1;
}

// Get hostname from address (stub)
extern "C" int enet_address_get_host_ip(
    const ENetAddress *address,
    char *hostName,
    size_t nameLength)
{
    // No addresses in offline mode
    return -1;
}

// Socket operations (all stubbed)
extern "C" int enet_socket_bind(int socket, const ENetAddress *address) {
    return -1;
}

extern "C" int enet_socket_listen(int socket, int backlog) {
    return -1;
}

extern "C" int enet_socket_get_address(int socket, ENetAddress *address) {
    return -1;
}

extern "C" void enet_host_bandwidth_limit(
    ENetHost *host,
    uint32_t incomingBandwidth,
    uint32_t outgoingBandwidth)
{
    // No bandwidth to limit in offline mode
}

extern "C" void enet_host_channel_limit(ENetHost *host, size_t channelLimit) {
    // No channels to limit in offline mode
}

// Utility: time in milliseconds (needed by some code)
extern "C" uint32_t enet_time_get(void) {
    // Return game time
    return (uint32_t)totalmillis;
}

extern "C" void enet_time_set(uint32_t newTimeBase) {
    // Can't set time in offline mode
}

// Peer helper functions
extern "C" void *enet_peer_get_data(const ENetPeer *peer) {
    return NULL;
}

extern "C" void enet_peer_set_data(ENetPeer *peer, void *data) {
    // No peer data in offline mode
}

// Host helper functions
extern "C" size_t enet_host_get_peers_count(const ENetHost *host) {
    return 0; // No peers in offline mode
}

extern "C" size_t enet_host_get_bytes_sent(const ENetHost *host) {
    return 0;
}

extern "C" size_t enet_host_get_bytes_received(const ENetHost *host) {
    return 0;
}

// CRC32 functions (stub implementation for offline mode)
extern "C" uint32_t enet_crc32(const ENetBuffer *buffers, size_t bufferCount) {
    // Simple CRC32 stub - returns 0 in offline mode
    return 0;
}

extern "C" void enet_crc32_inc(uint32_t *crc, uint8_t byte) {
    // Incremental CRC32 stub for offline mode
    // In real implementation, this would update CRC with new byte
    // For offline mode, just leave CRC unchanged
    // *crc stays the same
}

// Packet resize (stub)
extern "C" int enet_packet_resize(ENetPacket *packet, size_t dataLength) {
    if(!packet) return -1;

    // Reallocate data buffer
    uint8_t *newData = (uint8_t *)realloc(packet->data, dataLength);
    if(!newData) return -1;

    packet->data = newData;
    packet->dataLength = dataLength;
    return 0;
}

// Socket functions (all stubbed for offline mode)
// Note: ENetSocket is defined in enet.h, no need to redefine

extern "C" ENetSocket enet_socket_create(ENetSocketType type) {
    // No sockets in offline mode
    return (ENetSocket)-1;
}

extern "C" void enet_socket_destroy(ENetSocket socket) {
    // Nothing to destroy in offline mode
}

extern "C" int enet_socket_set_option(ENetSocket socket, ENetSocketOption option, int value) {
    // No socket options in offline mode
    return -1;
}

extern "C" int enet_socket_receive(ENetSocket socket, ENetAddress *address, ENetBuffer *buffers, size_t bufferCount) {
    // No data to receive in offline mode
    return -1;
}

extern "C" int enet_socket_send(ENetSocket socket, const ENetAddress *address, const ENetBuffer *buffers, size_t bufferCount) {
    // Can't send in offline mode
    return -1;
}

// Socket set selection (offline mode stub)
extern "C" int enet_socketset_select(ENetSocket maxSocket, ENetSocketSet *readSet, ENetSocketSet *writeSet, enet_uint32 timeout) {
    // No socket I/O in offline mode
    return 0;
}

// Host check events (offline mode stub)
extern "C" int enet_host_check_events(ENetHost *host, ENetEvent *event) {
    // No events in offline mode
    return 0;
}
