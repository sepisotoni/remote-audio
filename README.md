# remote-audio

Forward a PC's audio over your LAN, with no remote desktop session required.

- Windows host and Windows tray receiver; Linux sender also supported.
- WASAPI loopback capture and local playback, 48 kHz / 16-bit stereo.
- Default Windows tray settings: lossless PCM over encrypted UDP, 80 ms jitter buffer; TCP control and saved pairing.
- No cloud relay, no background console on the receiving computer. Reconnect from the notification area, or independently restart the host from its desktop shortcut.

## Install both Windows PCs

Open **Administrator PowerShell** and run:

```powershell
& ([scriptblock]::Create((irm https://raw.githubusercontent.com/sepisotoni/remote-audio/main/install.ps1)))
```

Alternatively download `RemoteAudio-Setup.exe` from [Releases](https://github.com/sepisotoni/remote-audio/releases/latest). The app is unsigned, so Windows may show SmartScreen. Review the script before running it. Installation does not install a virtual driver unless explicitly requested; use an existing output or install a trusted compatible virtual audio device. The included, signed MTT driver is optional on supported Windows 11/Server 2025 builds:

```powershell
& "$env:ProgramFiles\RemoteAudio\setup.ps1" -InstallVirtualDriver
```

### First-time setup

1. On the sending PC, open **Configure LAN Audio Host** from the Start menu. Choose the actual output receiving application audio, e.g. the speakers or a virtual cable selected in Windows Sound. Blank uses the current default. If virtual-cable render loopback delivers silence, choose its recording side (e.g. CABLE Output) as the optional recording endpoint. Windows must allow desktop apps to access recording endpoints in Privacy settings; the installer never changes this setting. Do not select a physical microphone unless intended. Optionally bind to the host's LAN IPv4. Enable hardware endpoint volume following only on a verified device that supports it; otherwise normal WASAPI capture is sufficient.
2. On the listening PC, open **Configure LAN Audio Receiver**. Enter the host's LAN address and the six-digit pairing code from the host. Leave playback blank to follow Windows' default output, or pick a specific local playback device.
3. Close the host pairing console after pairing and open **Repair LAN Audio Host** on its desktop. It launches the sender hidden. Both configured sides start automatically on their respective user's sign-in. The receiver tray opens the local volume mixer, reconnects or stops audio. The host repair does not need the receiver or SSH.

The firewall only permits TCP/UDP port **47899** from LocalSubnet, including directly connected LAN interfaces classified Public. Do not forward this port to the internet.

### If connected but silent

- Play audio on the host and confirm the actual app's output is the endpoint selected during host configuration. Windows per-app output routing can override its default. If the cable output meter shows signal but loopback is silent, configure its recording endpoint explicitly and check Windows recording privacy permissions.
- Select the desired speakers/headphones on the receiver and check its Windows volume mixer. Reconnect from the LAN Audio tray to pick up output changes.
- Run **Repair LAN Audio Host** locally; if routing changed, rerun **Configure LAN Audio Host**.
- Sender log: `%LOCALAPPDATA%\RemoteAudio\sender.log`; receiver tray log: `%LOCALAPPDATA%\RemoteAudio\tray-status.log`. A TCP connection does not prove that audio samples are being captured or played.
- To pair again, use **Pair a new receiver** on the host and **Configure LAN Audio Receiver** on the receiving PC.

Local config and pairing files stay in each user's LocalAppData, not GitHub. On uninstall run `& "$env:ProgramFiles\RemoteAudio\uninstall.ps1"` as administrator (settings retained; optional `-RemoveDriver`).

### CLI / development

`ra-sender --list` lists Windows outputs; --list-inputs lists recording endpoints. `ra-sender --port 47899 --device "<name>" --pair` opens a pairing session; --input "<recording device>" captures directly from a selected recording endpoint instead of render loopback; `--bind <IPv4>` limits listening interfaces; `--follow-volume` applies supported hardware endpoint attenuation. `ra-receiver <host> --port 47899 --quality high --buffer 80 --safe-local` uses PCM; `--quality medium|dynamic` enables ADPCM or adaptation. Use `--null --seconds 5` for a test without playback. Low-level CLI retains port 47800 when omitted; the packaged Windows launchers consistently use 47899.

Linux sender: `sudo apt install g++ make libssl-dev pulseaudio-utils`, then `linux/send.sh` (see its port arguments).

Build: `make test` on Linux, `make windows` with mingw-w64; `./package.sh` builds ZIP and NSIS installer. Automated tests cover pairing, transport, jitter and endpoint gain; the original reference setup successfully used real WASAPI capture/playback and PCM tests, but audio hardware and driver compatibility vary.

Security: AES-256-GCM with ephemeral ECDH plus pairing code or stored token. Custom unaudited protocol, not TLS/PAKE. Pair only on a trusted LAN; a host impersonator during pairing could derive the code. Tokens are stored locally unencrypted. No internet exposure.

[Protocol](docs/PROTOCOL.md) | [Work log](docs/WORKLOG.md) | [Tasks](tasks.md)

Third-party bundled optional [VirtualDrivers/Virtual-Audio-Driver](https://github.com/VirtualDrivers/Virtual-Audio-Driver) 25.7.14; license/notices in [third_party](third_party).
