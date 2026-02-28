#include "common.h"
#include "checksum.h"

/* ─────────────────────────────────────────────
   Build a complete UDPPayload frame
───────────────────────────────────────────── */
static void build_frame(UDPPayload *pkt,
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

    uint8_t src[6]   = CLIENT_MAC;
    uint8_t dst[6]   = AP_MAC;
    uint8_t bssid[6] = BSSID_MAC;
    memcpy(f->addr1, dst,   6);
    memcpy(f->addr2, src,   6);
    memcpy(f->addr3, bssid, 6);

    if (body_msg)
        strncpy(f->body, body_msg, FRAME_BODY_SIZE - 1);

    /* Calculate FCS — skip last 4 bytes (the fcs field itself) */
    f->fcs = getCheckSumValue(f, sizeof(IEEE80211Frame), 0, 4);
}

/* ─────────────────────────────────────────────
   Print frame info to stdout
───────────────────────────────────────────── */
static void print_frame_info(const char *direction, const IEEE80211Frame *f) {
    printf("\n[%s] Frame Type : %s\n", direction, frame_type_name(f->frame_control));
    printf("         Src MAC  : "); print_mac(f->addr2); printf("\n");
    printf("         Dst MAC  : "); print_mac(f->addr1); printf("\n");
    printf("         Body     : %s\n", f->body);
    printf("         FCS      : 0x%08X\n", f->fcs);
}

/* ─────────────────────────────────────────────
   Send a frame and wait for an expected response.
   Returns 1 on success, 0 on failure (no response after retries).
───────────────────────────────────────────── */
static int send_and_wait(int sockfd,
                         struct sockaddr_in *ap_addr,
                         UDPPayload *pkt,
                         uint8_t expected_type,
                         uint8_t expected_subtype)
{
    UDPPayload response;
    socklen_t  addr_len = sizeof(*ap_addr);
    int        retry    = 0;

    while (retry < MAX_RETRY) {

        /* ── Transmit ── */
        printf("\n>>> Sending : %s (attempt %d/%d)",
               frame_type_name(pkt->frame.frame_control),
               retry + 1, MAX_RETRY);
        print_frame_info("TX", &pkt->frame);

        if (sendto(sockfd, pkt, sizeof(UDPPayload), 0,
                   (struct sockaddr *)ap_addr, sizeof(*ap_addr)) < 0) {
            perror("sendto failed");
            return 0;
        }

        /* ── Start ack_timer via select() ── */
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(sockfd, &readfds);

        struct timeval timeout;
        timeout.tv_sec  = ACK_TIMEOUT_SEC;
        timeout.tv_usec = 0;

        int ready = select(sockfd + 1, &readfds, NULL, NULL, &timeout);

        if (ready < 0) {
            perror("select error");
            return 0;
        }

        if (ready == 0) {
            /* Timeout */
            printf("\n[TIMEOUT] No response received. Retransmitting...\n");
            retry++;
            continue;
        }

        /* ── Receive ── */
        memset(&response, 0, sizeof(response));
        ssize_t bytes = recvfrom(sockfd, &response, sizeof(response), 0,
                                 (struct sockaddr *)ap_addr, &addr_len);
        if (bytes < 0) {
            perror("recvfrom failed");
            retry++;
            continue;
        }

        /* ── Validate delimiters ── */
        if (response.start_of_frame != START_OF_FRAME ||
            response.end_of_frame   != END_OF_FRAME) {
            printf("[ERROR] Invalid frame delimiters. Discarding.\n");
            retry++;
            continue;
        }

        /* ── Validate FCS ── */
        IEEE80211Frame *rf = &response.frame;
        uint32_t expected_fcs = getCheckSumValue(rf, sizeof(IEEE80211Frame), 0, 4);
        if (rf->fcs != expected_fcs) {
            printf("[ERROR] FCS mismatch! Expected: 0x%08X  Got: 0x%08X\n",
                   expected_fcs, rf->fcs);
            retry++;
            continue;
        }

        /* ── Check frame type matches expected response ── */
        uint8_t rtype    = get_type(rf->frame_control);
        uint8_t rsubtype = get_subtype(rf->frame_control);

        if (rtype == expected_type && rsubtype == expected_subtype) {
            print_frame_info("RX", rf);
            printf("[OK] Received expected response: %s\n",
                   frame_type_name(rf->frame_control));
            return 1;
        } else {
            printf("[ERROR] Unexpected frame type received: %s\n",
                   frame_type_name(rf->frame_control));
            retry++;
        }
    }

    /* All retries exhausted */
    printf("\n[FAIL] Access Point does not respond.\n");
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

    /* AP address */
    struct sockaddr_in ap_addr;
    memset(&ap_addr, 0, sizeof(ap_addr));
    ap_addr.sin_family      = AF_INET;
    ap_addr.sin_port        = htons(AP_PORT);
    ap_addr.sin_addr.s_addr = inet_addr(AP_IP);

    printf("===========================================\n");
    printf("  IEEE 802.11 Client  —  CSEN 331\n");
    printf("===========================================\n");

    UDPPayload pkt;
    uint16_t seq = 0;

    /* ── Step 1: Probe Request ── */
    printf("\n[STEP 1] Probe Request\n");
    build_frame(&pkt, TYPE_MANAGEMENT, SUBTYPE_PROBE_REQ,
                "Probe Request from Client", seq++);
    if (!send_and_wait(sockfd, &ap_addr, &pkt,
                       TYPE_MANAGEMENT, SUBTYPE_PROBE_RESP)) goto done;

    /* ── Step 2: Association Request ── */
    printf("\n[STEP 2] Association Request\n");
    build_frame(&pkt, TYPE_MANAGEMENT, SUBTYPE_ASSOC_REQ,
                "Association Request from Client", seq++);
    if (!send_and_wait(sockfd, &ap_addr, &pkt,
                       TYPE_MANAGEMENT, SUBTYPE_ASSOC_RESP)) goto done;

    /* ── Step 3: RTS ── */
    printf("\n[STEP 3] RTS (Request To Send)\n");
    build_frame(&pkt, TYPE_CONTROL, SUBTYPE_RTS,
                "RTS from Client", seq++);
    if (!send_and_wait(sockfd, &ap_addr, &pkt,
                       TYPE_CONTROL, SUBTYPE_CTS)) goto done;

    /* ── Step 4: Data ── */
    printf("\n[STEP 4] Data Frame\n");
    build_frame(&pkt, TYPE_DATA, SUBTYPE_DATA,
                "Hello from Client! This is DATA.", seq++);
    if (!send_and_wait(sockfd, &ap_addr, &pkt,
                       TYPE_CONTROL, SUBTYPE_ACK)) goto done;

    printf("\n===========================================\n");
    printf("  All frames exchanged successfully!\n");
    printf("===========================================\n");

done:
    close(sockfd);
    return 0;
}
