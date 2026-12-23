# Protocol
Handshake: receiver sends `RA02`, mode (`C` code / `T` token), 16-byte device ID, 16-byte nonce, P-256 public key. Host replies status, nonce, public key. Keys = PBKDF2(SHA-256(ECDH secret) + code or token, nonces). The receiver sends the first encrypted message (formats), proving it knows the secret. After code pairing the host sends a 32-byte token (msgType 0x20). Pairing closes after one success, three wrong codes or 5 minutes. Status: 0 ok, 1 unknown device, 2 pairing closed.

TCP frames: `u32 length | AES-GCM(pdu)`. PDU: `u8 msgType | u8 0 | u16 bodySize | body`.

| Step | Direction | msgType | Body |
|---|---|---|---|
| Formats | R to S, then S to R | 0x07 | format IDs (1 PCM, 2 IMA ADPCM) |
| Quality mode | R to S | 0x0C | 0 dynamic, 1 medium, 2 high |
| Training | S to R, echoed | 0x06 | 64 bytes |
| UDP hello | R to S (UDP, 1/s) | - | address discovery and NAT keepalive |
| Wave2 | S to R (UDP) | 0x0D | u32 block, u32 ms timestamp, u8 format, data |
| Wave confirm | R to S | 0x05 | u32 block |
| Close | either | 0x01 | empty |

UDP datagram: `u64 counter | AES-GCM(payload)`. Audio: 48 kHz, 16-bit stereo, 5 ms blocks.
Dynamic quality drops to ADPCM when over 60 blocks (300 ms) are unconfirmed and returns to PCM after 5 s of good delivery.

## Differences from RDP
Simplified message layouts, block numbers are 32-bit, confirms carry no timing, training measures nothing yet, ADPCM is IMA, no AAC, own transport and encryption.
