# RemoteAudio

Forward computer sound and, optionally, a separately configured microphone over your own LAN. No remote desktop session or cloud relay required.

- 48 kHz / 16-bit stereo, encrypted UDP with TCP control, default lossless PCM and 80 ms jitter buffer.
- Independent computer audio and opt-in microphone streams, separately paired and routed.
- Lightweight native Windows tray, independent host recovery, and a native settings window that only runs when open.
- Supports Windows 10/Server 2019 onward on x64; bundled signed virtual audio driver is offered by default on supported Windows 11/Server 2025 sending installations. Linux sender remains available.

## Install

Download the single **[RemoteAudio-Setup.exe](https://github.com/sepisotoni/remote-audio/releases/latest)** release, or run from PowerShell:

~~~powershell
& ([scriptblock]::Create((irm https://raw.githubusercontent.com/sepisotoni/remote-audio/main/install.ps1)))
~~~

Setup opens a role selection: **Send sound from this PC**, **Listen to another PC**, or **Both**. Relaunch Setup to change the role, keeping or explicitly resetting saved settings and pairing. It installs only the binaries for the chosen roles, removes obsolete installer launchers, and configures LAN-only firewall rules on sending PCs. The virtual driver is optional (recommended on supported sending systems); its catalog signature, expected publisher and Windows compatibility are verified before installation. No microphone privacy setting is changed automatically.

The app installer itself is unsigned; Windows SmartScreen may warn. Review the script/release before running it. Advanced installation: pass -Role host, receiver or both; -Silent, -NoDriver, -ResetConfig and -NoStart to the command script. GUI setup accepts /ROLE=host, /ROLE=receiver, /ROLE=both, /NODRIVER, /RESETCONFIG, /NOSTART, and Inno's normal silent switches.

## Configure computer audio

1. Open **RemoteAudio Settings** on the sending computer. Choose **Send computer audio**, the actual Windows render endpoint, and **Generate pairing code**. Blank/default render follows Windows' default output. If virtual cable loopback is silent, explicitly select its *virtual recording side* in the advanced capture dropdown and tick the capture permission box. Windows recording privacy must allow desktop-app access when using recording endpoints; the app does not change it.
2. On the listening computer, select **Listen to another PC**. Enter the host address and matching six-digit code, choose your output and click **Pair and connect**.
3. The tray handles reconnect, start/stop and the local volume mixer. The sender's **Repair LAN Audio Host** desktop shortcut restarts the configured host streams directly, with no dependency on the listening PC or SSH.

Configured enabled streams start at sign-in. The settings process exits normally when closed; there is no persistent settings service or console. Pairing code is only needed the first time, and tokens remain local.

## Separate microphone forwarding (off by default)

The computer-audio stream uses TCP/UDP port 47899; the optional microphone stream uses 47900 with **different pairing files and output routing**. Enabling microphone does not replace or stop computer audio.

- On the sender, choose **Send microphone**, explicitly enable it, select the intended recording endpoint and give capture consent. Generate its own code. No physical microphone is ever auto-selected. Windows recording-access permission is required and remains under your control.
- On the receiver, choose **Receive microphone**, explicitly enable it and select a dedicated playback endpoint before pairing with the microphone's code. A virtual cable is recommended for passing the stream into voice/chat apps. Set that application's input to the cable's corresponding recording endpoint. Use a separate compatible virtual cable/device rather than the one already used for desktop audio if they must stay isolated.
- Avoid routing the microphone to physical speakers next to the sending microphone; this can create feedback. Physical output requires an explicit feedback acknowledgment. No microphone process, tray or sign-in link runs unless configured and enabled.

## Troubleshooting

- **Connected but silent:** confirm the sending application's actual output in Windows Sound, then verify the chosen host endpoint and receiver output/volume. When a virtual cable has a signal but render loopback is silent, select its recording side for computer audio capture and explicitly allow recording access. 
- **Reconnect:** right-click the tray; the receiver retries transient disconnects with bounded backoff. Use the independent host repair shortcut. To switch output or pair again, open Settings.
- **Logs:** user state is in %LOCALAPPDATA%\RemoteAudio. Desktop host log is sender.log, receiver tray log tray-status.log; microphone logs use the mic- prefix. Pairing folders are separate and are not published to GitHub.
- **Upgrade/uninstall:** Settings and pairing are retained by default. Setup role switching clears old application components and sign-in launchers for the deselected role without throwing away its config. Uninstall removes the program, shortcuts, and firewall rules. The bundled driver is removed only when this installation created it, so a pre-existing driver is retained. Choose reset to remove this user's saved settings. If uninstalling using another admin account, remove the ordinary user's sign-in links/settings from their own session.

## CLI and builds

~~~text
ra-sender --list
ra-sender --list-inputs
ra-sender --port 47899 --device "<render name>" --pair
ra-sender --port 47900 --input "<exact capture name>" --config "<separate host folder>" --pair
ra-receiver <host> --port 47899 --quality high --buffer 80 --safe-local
ra-receiver <host> --port 47900 --device "<dedicated playback>" --config "<separate client folder>" --quality high --buffer 80
~~~

The low-level sender/receiver CLI retains port 47800 when omitted. Explicit recording endpoints use exact names. For tests, use --tone on the sender and --null --seconds 5 on receiver; --pair-only pairs without playback. --follow-volume applies attenuation only on a supporting render endpoint. Linux sender: install g++, make, libssl-dev, pulseaudio-utils, then linux/send.sh.

Build and tests: make test on Linux; make windows cross-compiles the native executables with mingw-w64; ./package.sh creates the installer payload and verifies the pinned driver archive SHA-256. Compile installer/setup.iss with Inno Setup on Windows. CI verifies pairing, simultaneous independent streams, PCM, fresh and upgraded installs, roles, retained/reset data, signatures and uninstall before publishing.

### Reference performance

The original direct-LAN two-machine setup successfully carried 6,985 PCM packets in a 35-second test with no loss, drops or underruns after selecting the virtual recording endpoint. A separate digital end-to-end marker test measured 216–227 ms across 11 valid trials (median 219.263 ms; excludes the Bluetooth acoustic delay). Actual latency depends on capture, buffers, playback and hardware.

### Security

AES-256-GCM control/data with ephemeral ECDH plus pairing code/token. This is a custom unaudited protocol, not TLS/PAKE; a host impersonator during pairing could derive the code. Use a trusted LAN/VPN and do not forward ports to the internet. Firewall rules are limited to LocalSubnet. Tokens are stored locally unencrypted.

[Protocol](docs/PROTOCOL.md) | [Work log](docs/WORKLOG.md)

Bundled signed [VirtualDrivers/Virtual-Audio-Driver](https://github.com/VirtualDrivers/Virtual-Audio-Driver) 25.7.14. Notices in [third_party](third_party).
