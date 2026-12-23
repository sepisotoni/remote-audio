#!/bin/sh
# Sender (test tone) -> receiver (no sound card) over localhost.
B=$1; export RA_KEY=test-key-123456
$B/ra-sender --tone --port 47899 & S=$!; trap 'kill $S' EXIT; sleep 1
for q in high medium dynamic; do $B/ra-receiver 127.0.0.1 --port 47899 --null --seconds 3 --quality $q || exit 1; sleep 1; done
RA_KEY=wrong-key-123456 $B/ra-receiver 127.0.0.1 --port 47899 --null --seconds 1 && exit 1
echo "e2e passed"
