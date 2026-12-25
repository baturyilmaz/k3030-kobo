#!/usr/bin/env bash
# Copies K3030 to a Kobo and starts it: kobo/install.sh <address>
# The Kobo has no scp, so the file travels as text through SSH.
set -euo pipefail

target="$(cd "$(dirname "$0")" && pwd)"
kobo="root@${1:?usage: kobo/install.sh <address of the Kobo>}"
bundle="$target/dist/k3030.tgz"

[[ -f "$bundle" ]] || { echo "Run kobo/build.sh first." >&2; exit 1; }

{
  echo "uudecode -o /tmp/k3030.tgz << 'END_OF_BUNDLE'"
  uuencode -m "$bundle" k3030.tgz
  echo END_OF_BUNDLE
  cat << 'ON_THE_KOBO'
set -e
if ! pidof nickel > /dev/null; then
  echo "An app is already running. Press the power button to close it, then try again."
  exit 1
fi

tar xzf /tmp/k3030.tgz -C /tmp
mkdir -p /opt/gea-k3030
cp -r /tmp/k3030/. /opt/gea-k3030/
rm -r /tmp/k3030 /tmp/k3030.tgz
sync
/opt/gea-k3030/start.sh
echo "K3030 is starting."
ON_THE_KOBO
} | ssh "$kobo"
