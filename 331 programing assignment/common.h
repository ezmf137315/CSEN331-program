#ifndef COMMON_H
#define COMMON_H

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/select.h>

/* ─────────────────────────────────────────────
   Network Configuration
───────────────────────────────────────────── */
#define AP_PORT        9000
#define AP_IP          "127.0.0.1"
#define BUFFER_SIZE    2048

/* ─────────────────────────────────────────────
   Frame Delimiters
───────────────────────────────────────────── */
#define START_OF_FRAME 0xFFFF
#define END_OF_FRAME   0xFFFF

/* ─────────────────────────────────────────────
   Timer & Retry Settings
───────────────────────────────────────────── */
#define ACK_TIMEOUT_SEC  3
#define MAX_RETRY        3

/* ─────────────────────────────────────────────
   Frame Control: Type Values
───────────────────────────────────────────── */
#define TYPE_MANAGEMENT  0x00
#define TYPE_CONTROL     0x01
#define TYPE_DATA        0x02

/* ─────────────────────────────────────────────
   Frame Control: Subtype Values
───────────────────────────────────────────── */
// Management subtypes
#define SUBTYPE_ASSOC_REQ      0x00
#define SUBTYPE_ASSOC_RESP     0x01
#define SUBTYPE_PROBE_REQ      0x04
#define SUBTYPE_PROBE_RESP     0x05

// Control subtypes
#define SUBTYPE_RTS            0x0B
#define SUBTYPE_CTS            0x0C
#define SUBTYPE_ACK            0x0D

// Data subtype
#define SUBTYPE_DATA           0x00

/* ─────────────────────────────────────────────
   MAC Addresses (simulated)
───────────────────────────────────────────── */
#define CLIENT_MAC  {0x00, 0x11, 0x22, 0x33, 0x44, 0x55}
#define AP_MAC      {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF}
#define BSSID_MAC   {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF}

/* ─────────────────────────────────────────────
   Frame Body (fixed 256 bytes for simplicity)
───────────────────────────────────────────── */
#define FRAME_BODY_SIZE 64

/* ─────────────────────────────────────────────
   IEEE 802.11 Frame Structure
───────────────────────────────────────────── */
typedef struct __attribute__((packed)) {
    uint16_t frame_control;         // Type + Subtype info packed here
    uint16_t duration;
    uint8_t  addr1[6];              // Destination MAC
    uint8_t  addr2[6];              // Source MAC
    uint8_t  addr3[6];              // BSSID
    uint16_t seq_control;
    char     body[FRAME_BODY_SIZE]; // Frame body / payload text
    uint32_t fcs;                   // Frame Check Sequence (calculated last)
} IEEE80211Frame;

/* ─────────────────────────────────────────────
   UDP Payload Wrapper
───────────────────────────────────────────── */
typedef struct __attribute__((packed)) {
    uint16_t      start_of_frame;   // 0xFFFF
    IEEE80211Frame frame;
    uint16_t      end_of_frame;     // 0xFFFF
} UDPPayload;

/* ─────────────────────────────────────────────
   Helper: Build frame_control field
   Packs protocol_version(2), type(2), subtype(4) into low byte
───────────────────────────────────────────── */
static inline uint16_t build_frame_control(uint8_t type, uint8_t subtype) {
    // Bit layout (little-endian style):
    // [0-1] protocol version = 0
    // [2-3] type
    // [4-7] subtype
    uint8_t low = (uint8_t)((subtype << 4) | (type << 2) | 0x00);
    uint8_t high = 0x00; // flags all zero for simplicity
    return (uint16_t)((high << 8) | low);
}

static inline uint8_t get_type(uint16_t fc) {
    return (fc & 0x000C) >> 2;
}

static inline uint8_t get_subtype(uint16_t fc) {
    return (fc & 0x00F0) >> 4;
}

/* ─────────────────────────────────────────────
   Helper: Print MAC address
───────────────────────────────────────────── */
static inline void print_mac(const uint8_t mac[6]) {
    printf("%02X:%02X:%02X:%02X:%02X:%02X", 
           mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

/* ─────────────────────────────────────────────
   Helper: Frame type name for display
───────────────────────────────────────────── */
static inline const char* frame_type_name(uint16_t fc) {
    uint8_t type    = get_type(fc);
    uint8_t subtype = get_subtype(fc);

    if (type == TYPE_MANAGEMENT) {
        if (subtype == SUBTYPE_ASSOC_REQ)  return "Association Request";
        if (subtype == SUBTYPE_ASSOC_RESP) return "Association Response";
        if (subtype == SUBTYPE_PROBE_REQ)  return "Probe Request";
        if (subtype == SUBTYPE_PROBE_RESP) return "Probe Response";
    }
    if (type == TYPE_CONTROL) {
        if (subtype == SUBTYPE_RTS) return "RTS";
        if (subtype == SUBTYPE_CTS) return "CTS";
        if (subtype == SUBTYPE_ACK) return "ACK";
    }
    if (type == TYPE_DATA) {
        if (subtype == SUBTYPE_DATA) return "Data";
    }
    return "Unknown";
}

#endif /* COMMON_H */
