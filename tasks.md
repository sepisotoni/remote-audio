# Tasks
## Done
- [x] Core protocol, encryption, ADPCM, jitter buffer, tests
- [x] WASAPI capture/playback code, Linux sender
- [x] Driver tool, installer, install command, docs

## Verify on real Windows (next)
- [ ] Driver install and uninstall on a clean PC, signature accepted, test mode off
- [ ] Capture from the virtual device; playback on a second PC
- [ ] Latency and drift over 30+ minutes
- [ ] install.ps1 one-liner and Setup.exe

## Later
- [ ] Switch default output to the virtual device automatically and restore it
- [ ] AAC codec
- [ ] Microphone (MS-RDPEAI style)
- [ ] Real training/bandwidth measurement
- [ ] TLS or a key exchange with forward secrecy
- [ ] Run sender at startup / tray app
- [ ] Sign our own exes
