=========================================
  CSEN 331 — Programming Assignment
  IEEE 802.11 Client / Access Point (AP)
=========================================

AUTHOR  : [Your Name Here]
COURSE  : CSEN 331 Wireless & Mobile Networks

-----------------------------------------
FILE STRUCTURE
-----------------------------------------
  common.h    — Shared frame structures, constants, and helper functions
  checksum.h  — FCS checksum functions (provided by assignment)
  ap.c        — Access Point (UDP Server)
  client.c    — Mobile Client (UDP Client)
  Makefile    — Build system

-----------------------------------------
HOW TO COMPILE
-----------------------------------------
  Open a terminal in the project directory and run:

    make

  This will produce two executables:
    ./ap        (Access Point)
    ./client    (Client)

  To clean compiled files:
    make clean

-----------------------------------------
HOW TO RUN
-----------------------------------------
  Step 1 — Start the Access Point FIRST in one terminal:

    ./ap

  Step 2 — In a SECOND terminal, run the client:

    ./client

  Both programs run on localhost (127.0.0.1) using UDP port 9000.
  You can change AP_IP and AP_PORT in common.h if needed.

-----------------------------------------
EXPECTED OUTPUT (CLIENT)
-----------------------------------------
  [STEP 1] Probe Request
  >>> Sending : Probe Request ...
  [RX] Frame Type : Probe Response
  [OK] Received expected response: Probe Response

  [STEP 2] Association Request
  >>> Sending : Association Request ...
  [OK] Received expected response: Association Response

  [STEP 3] RTS (Request To Send)
  >>> Sending : RTS ...
  [OK] Received expected response: CTS

  [STEP 4] Data Frame
  >>> Sending : Data ...
  [OK] Received expected response: ACK

  All frames exchanged successfully!

-----------------------------------------
TIMEOUT / RETRY BEHAVIOUR
-----------------------------------------
  - ack_timer is set to 3 seconds.
  - If no valid response is received within the timer,
    the client retransmits the same frame.
  - Maximum retries: 3.
  - If all 3 retries fail, the client prints:
      "Access Point does not respond."
    and terminates.

-----------------------------------------
FCS (Frame Check Sequence)
-----------------------------------------
  - Every transmitted frame has its FCS calculated using
    getCheckSumValue() before sending.
  - Every received frame has its FCS re-calculated and
    compared with the received FCS field.
  - If FCS does not match, the frame is discarded and
    an error message is displayed.

-----------------------------------------
NOTES
-----------------------------------------
  - All frame structures use __attribute__((packed)) to
    prevent compiler padding, which is required for
    accurate FCS calculation.
  - The AP runs in an infinite loop and can handle
    multiple client connections sequentially.
=========================================
