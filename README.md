# remote-audio
Audio-only forwarding modelled on RDP's audio redirection (MS-RDPEA). Not compatible with `mstsc`.

**Status: v0.1.0, early.** CI verifies on Windows: sender to receiver with a test tone, and driver install/uninstall (Windows Server 2025). **Not yet tested:** capturing and playing real audio on Windows, Setup.exe, latency and drift.

## Install (Windows, administrator PowerShell)
This repo is private, so you need a fine-grained token with read-only Contents access.
```powershell
$env:GH_TOKEN='<token>'; $env:RA_ROLE='sender'   # or 'receiver'
irm -Headers @{Authorization="Bearer $env:GH_TOKEN"; Accept='application/vnd.github.raw'} https://api.github.com/repos/sepisotoni/remote-audio/contents/install.ps1 | iex
```
If the repo is made public: `irm https://raw.githubusercontent.com/sepisotoni/remote-audio/main/install.ps1 | iex`

Or download `RemoteAudio-Setup.exe` from Releases (tick "Sender setup" on the sending PC). It is unsigned, so SmartScreen will warn.

**Sender needs Windows 11** (build 22000+). Windows may ask whether to install software from **SignPath Foundation**; that is the driver publisher. The receiver does not need the driver.

## Use
1. Sender: set **Virtual Audio Driver by MTT** as the Windows output.
2. Sender: `ra-sender --key "a long passphrase" --device "Virtual Audio"`
3. Receiver: `ra-receiver <sender-ip> --key "a long passphrase"`

Options: `--quality dynamic|medium|high`, `--buffer 40` (ms), `--port 47800` (TCP and UDP), `--list` (sender outputs).

## Linux sender
`sudo apt install g++ make libssl-dev pulseaudio-utils`, then `RA_KEY='...' linux/send.sh`.
Linux playback is not supported.

## Build
`make test` (Linux). `make windows` (needs mingw-w64).

## Security
Traffic is AES-256-GCM with keys derived from your passphrase (PBKDF2). This is **not** TLS and has no forward secrecy, and captured traffic can be used to guess weak passphrases. Use a long random one, and use it on a trusted LAN or VPN, not the open internet.

## Third party
The signed driver in releases is [VirtualDrivers/Virtual-Audio-Driver](https://github.com/VirtualDrivers/Virtual-Audio-Driver) 25.7.14, unmodified. See `third_party/`.
