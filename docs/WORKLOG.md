# Work log
## v0.1.0 (2026-12-23)
- C++ sender and receiver, encrypted TCP control and UDP audio, PCM and IMA ADPCM, jitter buffer with drift correction.
- Linux sender via a PipeWire/PulseAudio null sink.
- Windows driver tool, setup/uninstall scripts, NSIS installer, one-line bootstrap.
- Verified: unit tests and localhost end-to-end on Linux; see tasks.md for what is unverified.

### Problems found and fixed
- `linux/` folder shadowed the `make linux` target (added .PHONY).
- Admin check in setup.ps1 rejected administrators.
- Signed driver INF targets Windows 11 only (upstream README says Windows 10 too).
- Driver publisher prompt blocks unattended installs; CI pre-trusts it on the runner only.

## v0.2.0
- Code pairing with ECDH and saved tokens replaces --key.
- One installer with the driver included, shortcuts, older Windows skips the driver.
