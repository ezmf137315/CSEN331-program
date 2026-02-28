#include "common.h"
#include "checksum.h"

/* ─────────────────────────────────────────────
   Build a response UDPPayload
───────────────────────────────────────────── */
static void build_response(UDPPayload *pkt,
                            uint8_t type, uint8_t subtype,
                            const char *body_msg,
                            uint16_t seq)
{
    memset(pkt, 0, sizeof(UDPPayload));

    pkt->start_of_frame = START_OF_FRAME;
    pkt->end_of_frame   = END_OF_FRAME;

    IEEE80211Frame *f = &pkt->frame;

    f->frame_control = build_frame_control(type, subtype);
    f->duration      = 0;
    f->seq_control   = seq;

    /* AP is the source for responses */
    uint8_t src[6]   = AP_MAC;
    uint8_t dst[6]   = CLIENT_MAC;
    uint8_t bssid[6] = BSSID_MAC;
    memcpy(f->addr1, dst,   6);
    memcpy(f->addr2, src,   6);
    memcpy(f->addr3, bssid, 6);

    if (body_msg)
        strncpy(f->body, body_msg, FRAME_BODY_SIZE - 1);

    /* Calculate FCS */
    f->fcs = getCheckSumValue(f, sizeof(IEEE80211Frame), 0, 4);
}

/* ─────────────────────────────────────────────
   Print frame info
───────────────────────────────────────────── */
static void print_frame_info(const char *direction, const IEEE80211Frame *f) {
    printf("\n[%s] Frame Type : %s\n", direction, frame_type_name(f->frame_control));
    printf("         Src MAC  : "); print_mac(f->addr2); printf("\n");
    printf("         Dst MAC  : "); print_mac(f->addr1); printf("\n");
    printf("         Body     : %s\n", f->body);
    printf("         FCS      : 0x%08X\n", f->fcs);
}

/* ─────────────────────────────────────────────
   Process incoming frame and determine response
   Returns 1 if a valid response was built, 0 otherwise
───────────────────────────────────────────── */
static int process_frame(const IEEE80211Frame *req,
                          UDPPayload *response,
                          uint16_t seq)
{
    uint8_t type    = get_type(req->frame_control);
    uint8_t subtype = get_subtype(req->frame_control);

    if (type == TYPE_MANAGEMENT && subtype == SUBTYPE_PROBE_REQ) {
        printf("[AP] Received Probe Request → Sending Probe Response\n");
        build_response(response, TYPE_MANAGEMENT, SUBTYPE_PROBE_RESP,
                       "Probe Response from AP", seq);
        return 1;
    }

    if (type == TYPE_MANAGEMENT && subtype == SUBTYPE_ASSOC_REQ) {
        printf("[AP] Received Association Request → Sending Association Response\n");
        build_response(response, TYPE_MANAGEMENT, SUBTYPE_ASSOC_RESP,
                       "Association Response from AP", seq);
        return 1;
    }

    if (type == TYPE_CONTROL && subtype == SUBTYPE_RTS) {
        printf("[AP] Received RTS → Sending CTS\n");
        build_response(response, TYPE_CONTROL, SUBTYPE_CTS,
                       "CTS from AP", seq);
        return 1;
    }

    if (type == TYPE_DATA && subtype == SUBTYPE_DATA) {
        printf("[AP] Received Data → Sending ACK\n");
        build_response(response, TYPE_CONTROL, SUBTYPE_ACK,
                       "ACK from AP", seq);
        return 1;
    }

    printf("[AP][ERROR] Unknown frame type: type=%d subtype=%d\n", type, subtype);
    return 0;
}

/* ─────────────────────────────────────────────
   Main
───────────────────────────────────────────── */
int main(void) {
    /* Create UDP socket */
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket creation failed");
        exit(EXIT_FAILURE);
    }

    /* Allow port reuse */
    int opt = 1;
    setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    /* Bind to port */
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family      = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port        = htons(AP_PORT);

    if (bind(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("===========================================\n");
    printf("  IEEE 802.11 Access Point  —  CSEN 331\n");
    printf("  Listening on port %d ...\n", AP_PORT);
    printf("===========================================\n");

    uint16_t seq = 0;

    /* ── Main receive loop ── */
    while (1) {
        UDPPayload incoming;
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);

        memset(&incoming, 0, sizeof(incoming));

        ssize_t bytes = recvfrom(sockfd, &incoming, sizeof(incoming), 0,
                                 (struct sockaddr *)&client_addr, &client_len);
        if (bytes < 0) {
            perror("recvfrom error");
            continue;
        }

        printf("\n-------------------------------------------\n");
        printf("[AP] Packet received from %s:%d (%zd bytes)\n",
               inet_ntoa(client_addr.sin_addr),
               ntohs(client_addr.sin_port),
               bytes);

        /* ── Validate delimiters ── */
        if (incoming.start_of_frame != START_OF_FRAME ||
            incoming.end_of_frame   != END_OF_FRAME) {
            printf("[AP][ERROR] Invalid frame delimiters. Discarding packet.\n");
            continue;
        }

        /* ── Validate FCS ── */
        IEEE80211Frame *f = &incoming.frame;
        uint32_t expected_fcs = getCheckSumValue(f, sizeof(IEEE80211Frame), 0, 4);

        if (f->fcs != expected_fcs) {
            printf("[AP][ERROR] FCS check FAILED!\n");
            printf("            Received  FCS: 0x%08X\n", f->fcs);
            printf("            Calculated FCS: 0x%08X\n", expected_fcs);
            continue;
        }

        printf("[AP] FCS check PASSED (0x%08X)\n", f->fcs);
        print_frame_info("RX", f);

        /* ── Build and send response ── */
        UDPPayload response;
        if (process_frame(f, &response, seq++)) {
            print_frame_info("TX", &response.frame);
            if (sendto(sockfd, &response, sizeof(UDPPayload), 0,
                       (struct sockaddr *)&client_addr, client_len) < 0) {
                perror("[AP] sendto failed");
            } else {
                printf("[AP] Response sent: %s\n",
                       frame_type_name(response.frame.frame_control));
            }
        }
    }

    close(sockfd);
    return 0;
}
