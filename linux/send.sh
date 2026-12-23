#!/bin/sh
# Linux sender: creates a virtual "remote_audio" sink (PipeWire or PulseAudio), streams it, restores on exit.
# Usage: RA_KEY='your passphrase' linux/send.sh
set -e
cd "$(dirname "$0")/.."
command -v pactl >/dev/null && command -v parec >/dev/null || { echo "Install pulseaudio-utils"; exit 1; }
[ -x build/linux/ra-sender ] || make linux
old=$(pactl get-default-sink)
mod=$(pactl load-module module-null-sink sink_name=remote_audio sink_properties=device.description=RemoteAudio)
trap 'pactl set-default-sink "$old"; pactl unload-module "$mod"' EXIT
trap 'exit 0' INT TERM
pactl set-default-sink remote_audio
build/linux/ra-sender "$@"
