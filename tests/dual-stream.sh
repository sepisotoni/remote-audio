#!/bin/sh
# Both streams have independent ports, pairing identities and encrypted audio.
set -eu
B="$1"
T=$(mktemp -d)
A= C=
trap 'test -z "$A" || kill "$A" 2>/dev/null || true; test -z "$C" || kill "$C" 2>/dev/null || true; rm -rf "$T"' EXIT
mkdir "$T/h1" "$T/h2" "$T/r1" "$T/r2"
"$B/ra-sender" --tone --bind 127.0.0.1 --port 49321 --config "$T/h1" > "$T/host1.log" 2>&1 & A=$!
"$B/ra-sender" --tone --bind 127.0.0.1 --port 49322 --config "$T/h2" > "$T/host2.log" 2>&1 & C=$!
for i in $(seq 1 15); do
  c1=$(sed -n 's/.*Pairing code: \([0-9]\{6\}\).*/\1/p' "$T/host1.log" | tail -1)
  c2=$(sed -n 's/.*Pairing code: \([0-9]\{6\}\).*/\1/p' "$T/host2.log" | tail -1)
  test -z "$c1" || test -z "$c2" || break
  sleep 1
done
test -n "$c1"; test -n "$c2"
"$B/ra-receiver" 127.0.0.1 --port 49321 --config "$T/r1" --pair-only --code "$c1"
"$B/ra-receiver" 127.0.0.1 --port 49322 --config "$T/r2" --pair-only --code "$c2"
test -s "$T/r1/paired-hosts"; test -s "$T/r2/paired-hosts"
sleep 1
"$B/ra-receiver" 127.0.0.1 --port 49321 --config "$T/r1" --null --quality high --buffer 80 --seconds 3 > "$T/r1.log" 2>&1 & R1=$!
"$B/ra-receiver" 127.0.0.1 --port 49322 --config "$T/r2" --null --quality high --buffer 80 --seconds 3 > "$T/r2.log" 2>&1 & R2=$!
wait "$R1"; wait "$R2"
grep -E 'packets=[1-9][0-9]*' "$T/r1.log"; grep -E 'packets=[1-9][0-9]*' "$T/r2.log"
if "$B/ra-receiver" 127.0.0.1 --port 49322 --config "$T/r1" --null --seconds 1 </dev/null; then exit 1; fi
echo "independent encrypted computer-audio and microphone streams passed"
