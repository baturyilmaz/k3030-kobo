#!/bin/sh
# Runs the app in place of Kobo's app, then restarts the Kobo, which brings Kobo's app back.
# Log: /tmp/gea-app.log, copied to last-run.log here because the restart clears /tmp.
#
# Settings in kobo.env:
#   GEA_RPIOS_WIDTH, GEA_RPIOS_HEIGHT, GEA_RPIOS_DPR  the canvas, 1072 x 1448 at 2 by default
#   KOBO_TIME_LIMIT_MINUTES                           when the Kobo restarts by itself, 30 by default, or none
cd "$(dirname "$0")" || exit 1

# Continue in a new session, so the app outlives the SSH connection that started it.
if [ "$1" != detached ]; then
  setsid ./start.sh detached < /dev/null > /tmp/gea-app.log 2>&1 &
  exit 0
fi

restart_kobo() {
  cp /tmp/gea-app.log last-run.log
  sync
  reboot
}

# shellcheck source=/dev/null
[ -f kobo.env ] && . ./kobo.env

minutes="${KOBO_TIME_LIMIT_MINUTES:-30}"
if [ "$minutes" != none ]; then
  limit=$((minutes * 60))
  (sleep "$limit"; restart_kobo) &
fi

trap restart_kobo EXIT
trap exit HUP INT TERM

killall sickel-launcher.sh fontickel-launcher.sh strickel-launcher.sh sickel fontickel strickel hindenburg nickel

seconds=0
while pidof nickel > /dev/null; do
  if [ "$seconds" -ge 10 ]; then
    echo "nickel is still running"
    exit 1
  fi

  sleep 1
  seconds=$((seconds + 1))
done

export GEA_RPIOS_WIDTH="${GEA_RPIOS_WIDTH:-1072}"
export GEA_RPIOS_HEIGHT="${GEA_RPIOS_HEIGHT:-1448}"
export GEA_RPIOS_SCALE=1
export GEA_RPIOS_DPR="${GEA_RPIOS_DPR:-2}"
export GEA_RPIOS_STORAGE_DIR="$PWD/storage"

./lib/ld-linux-armhf.so.3 --library-path ./lib ./app
echo "The app ended with status $?"
