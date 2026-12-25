#!/usr/bin/env bash
# Builds the app for the Kobo Clara Colour. Writes dist/k3030/ and dist/k3030.tgz.
set -euo pipefail

target="$(cd "$(dirname "$0")" && pwd)"
app="$(cd "$target/../app" && pwd)"

mkdir -p "$target/dist"
docker build --quiet --tag kobo-gea-build "$target/docker"
docker run --rm \
  --volume "$app:/app:ro" \
  --volume "$target:/target:ro" \
  --volume "$target/dist:/dist" \
  kobo-gea-build /target/bundle.sh
