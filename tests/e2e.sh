#!/bin/sh
# Sender (test tone) -> receiver (no sound card) over localhost: pairing, reconnect, forget.
B=$1; export RA_CONFIG=$(mktemp -d 2>/dev/null || echo ra-test); H="$B/ra-receiver 127.0.0.1 --port 47899 --null"
$B/ra-sender --tone --port 47899 > sender.log 2>&1 & S=$!; trap 'kill $S; cat sender.log' EXIT; sleep 2
code() { grep -o 'ode: [0-9]*' sender.log | tail -1 | cut -c6-; }
good=$(code); bad=000000; [ "$good" = "$bad" ] && bad=111111
$H --code $bad --seconds 1 </dev/null && exit 1; sleep 3
$H --code $good --seconds 3 --quality high </dev/null || exit 1; sleep 1
$H --code $good --seconds 1 </dev/null && exit 1; sleep 1   # pairing must now be closed
for q in medium dynamic; do $H --seconds 3 --quality $q </dev/null || exit 1; sleep 1; done
$B/ra-sender --forget; $H --seconds 1 </dev/null && exit 1
echo "e2e passed"
