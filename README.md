<p align="center"><img src="assets/logo.svg" width="128" alt="remote-audio logo"></p>
<h1 align="center">remote-audio</h1>
<p align="center">Send your Windows or Linux PC’s sound to another Windows PC. Audio only, modelled on how RDP does it.</p>
<p align="center">
  <a href="https://github.com/sepisotoni/remote-audio/actions/workflows/ci.yml"><img src="https://github.com/sepisotoni/remote-audio/actions/workflows/ci.yml/badge.svg?branch=main" alt="CI status"></a>
  <a href="https://github.com/sepisotoni/remote-audio/releases/latest"><img src="https://img.shields.io/github/v/release/sepisotoni/remote-audio" alt="Latest release"></a>
</p>

> **Early release (v0.2.0).** CI checks sender to receiver with a test tone and pairing, silent `Setup.exe` and driver install on Windows Server 2025. Real audio capture and playback on Windows, latency and drift are **not yet tested**.

## How it works
```mermaid
flowchart LR
  A[Apps] --> V[Virtual speaker] --> S[ra-sender]
  S -- "control: TCP / audio: UDP, encrypted" --> R[ra-receiver] --> P[Speakers]
```
Format negotiation, quality modes, timestamped audio blocks and confirmations follow the ideas of MS-RDPEA. It is **not** compatible with `mstsc`.

## Install (both PCs)
Download **`RemoteAudio-Setup.exe`** from [Releases](https://github.com/sepisotoni/remote-audio/releases/latest) and run it. The driver is included. It is unsigned, so SmartScreen will warn.

On Windows 11 it also installs the virtual audio driver, and Windows may ask whether to trust **SignPath Foundation**, the driver’s publisher. Older Windows skips the driver and shares the normal sound output.

## Use
1. On the PC with the sound, open **Share this PC (host)**. On first run it shows its address and a 6-digit code, valid for 5 minutes.
2. On the other PC, open **Connect to a PC**, then type the address and code.
3. Pairing then closes: the host accepts only paired PCs. The code is replaced by a random permanent key, so next time just press Enter at the address prompt.

To add another PC, type `p` and press Enter in the host window.

Optional on Windows 11: set **Virtual Audio Driver by MTT** as the host’s output to keep the host silent.

| Option | Meaning |
|---|---|
| `ra-sender --pair` | Open pairing on start |
| `ra-sender --forget` | Forget all paired PCs |
| `ra-sender --list` / `--device <name>` | Pick which output to share |
| `ra-receiver <host> --quality dynamic\|medium\|high` | Adaptive, ADPCM or raw PCM |
| `ra-receiver <host> --buffer 40` | Jitter buffer in ms |
| `--port 47800` | TCP and UDP port, on both |

To remove it, run `& "$env:ProgramFiles\RemoteAudio\uninstall.ps1"` as administrator.

### Linux sender
`sudo apt install g++ make libssl-dev pulseaudio-utils`, then `linux/send.sh`. Linux playback is not supported.

## Build
`make test` (Linux). `make windows` (needs mingw-w64). `./package.sh` (release zip and installer; needs NSIS).

## Security
Traffic is AES-256-GCM with keys from an ECDH exchange plus your pairing code, then a saved random token. This is custom, unaudited, and **not** TLS or a PAKE: someone able to impersonate the host while you pair could work out the code. Use it on a trusted LAN or VPN, not the open internet. Tokens are stored unencrypted in your user profile.

## More
[Protocol](docs/PROTOCOL.md) · [Work log](docs/WORKLOG.md) · [Tasks](tasks.md)

## Third party
Releases include [VirtualDrivers/Virtual-Audio-Driver](https://github.com/VirtualDrivers/Virtual-Audio-Driver) 25.7.14, unmodified. Notices are in [third_party](third_party).
