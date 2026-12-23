<p align="center"><img src="assets/logo.svg" width="128" alt="remote-audio logo"></p>
<h1 align="center">remote-audio</h1>
<p align="center">Send your Windows or Linux PC’s sound to another Windows PC. Audio only, modelled on how RDP does it.</p>
<p align="center">
  <a href="https://github.com/sepisotoni/remote-audio/actions/workflows/ci.yml"><img src="https://github.com/sepisotoni/remote-audio/actions/workflows/ci.yml/badge.svg?branch=main" alt="CI status"></a>
  <a href="https://github.com/sepisotoni/remote-audio/releases/latest"><img src="https://img.shields.io/github/v/release/sepisotoni/remote-audio" alt="Latest release"></a>
</p>

> **Early release (v0.1.0).** CI checks sender to receiver with a test tone and driver install/uninstall on Windows Server 2025. Real audio capture and playback on Windows, `Setup.exe`, latency and drift are **not yet tested**.

## How it works
```mermaid
flowchart LR
  A[Apps] --> V[Virtual speaker] --> S[ra-sender]
  S -- "control: TCP / audio: UDP, encrypted" --> R[ra-receiver] --> P[Speakers]
```
Format negotiation, quality modes, timestamped audio blocks and confirmations follow the ideas of MS-RDPEA. It is **not** compatible with `mstsc`.

## Install
In an **administrator** PowerShell:
```powershell
$env:RA_ROLE='sender'   # or 'receiver'
irm https://raw.githubusercontent.com/sepisotoni/remote-audio/main/install.ps1 | iex
```
Or download `RemoteAudio-Setup.exe` from [Releases](https://github.com/sepisotoni/remote-audio/releases/latest) and tick “Sender setup” on the sending PC. It is unsigned, so SmartScreen will warn.

The **sender needs Windows 11** (build 22000+). Windows may ask whether to install software from **SignPath Foundation**, the driver’s publisher. The receiver needs no driver.

## Use
1. On the sender, set **Virtual Audio Driver by MTT** as the sound output.
2. Sender: `& "$env:ProgramFiles\RemoteAudio\ra-sender.exe" --key "a long passphrase" --device "Virtual Audio"`
3. Receiver: `& "$env:ProgramFiles\RemoteAudio\ra-receiver.exe" <sender-ip> --key "a long passphrase"`

| Option | Meaning |
|---|---|
| `--quality dynamic\|medium\|high` | Receiver: adaptive, ADPCM or raw PCM |
| `--buffer 40` | Receiver: jitter buffer in ms |
| `--port 47800` | TCP and UDP port |
| `--list` | Sender: list output devices |

To remove it, run `& "$env:ProgramFiles\RemoteAudio\uninstall.ps1"` as administrator.

### Linux sender
`sudo apt install g++ make libssl-dev pulseaudio-utils`, then `RA_KEY='...' linux/send.sh`. Linux playback is not supported.

## Build
`make test` (Linux). `make windows` (needs mingw-w64). `./package.sh` (release zip and installer; needs NSIS).

## Security
Traffic is AES-256-GCM with keys derived from your passphrase (PBKDF2). This is **not** TLS and has no forward secrecy, and captured traffic can be used to guess weak passphrases. Use a long random one, on a trusted LAN or VPN, not the open internet.

## More
[Protocol](docs/PROTOCOL.md) · [Work log](docs/WORKLOG.md) · [Tasks](tasks.md)

## Third party
Releases include [VirtualDrivers/Virtual-Audio-Driver](https://github.com/VirtualDrivers/Virtual-Audio-Driver) 25.7.14, unmodified. Notices are in [third_party](third_party).
