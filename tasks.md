# Tasks
## Done
- [x] Core protocol, encryption, ADPCM, jitter buffer, tests
- [x] WASAPI capture/playback code, Linux sender
- [x] Driver tool, installer, install command, docs

## Verify on real Windows (next)
- [x] Driver install/uninstall on a CI runner (Server 2025), signature valid
- [ ] Same on a real Windows 11 PC, including the publisher prompt
- [ ] Capture from the virtual device; playback on a second PC
- [ ] Latency and drift over 30+ minutes
- [ ] Setup.exe run by hand (silent install tested in CI)
- [ ] Code pairing between two real PCs; Linux host with Windows receiver
- [ ] Unattended driver install (publisher prompt)

## Later
- [ ] Switch default output to the virtual device automatically and restore it
- [ ] AAC codec
- [ ] Microphone (MS-RDPEAI style)
- [ ] Real training/bandwidth measurement
- [ ] Replace custom pairing with a proper PAKE
- [ ] Dialog windows instead of console prompts
- [ ] Run sender at startup / tray app
- [ ] Sign our own exes
