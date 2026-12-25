#!/usr/bin/env bash
# Runs inside the kobo-gea-build image: compiles /app and writes a self-contained bundle to /dist.
set -euo pipefail

export CC=armv7-linux-gnueabihf-clang
export CXX=armv7-linux-gnueabihf-clang++
export PKG_CONFIG_LIBDIR=/usr/lib/arm-linux-gnueabihf/pkgconfig
export GEA_SDL2_CONFIG=/target/shim/sdl2-config
export GEA_BUILD_JOBS=6
loader=/lib/ld-linux-armhf.so.3

# shellcheck source=/dev/null
[[ -f /app/kobo.env ]] && . /app/kobo.env

export GEA_RPIOS_FONT_VIEWPORT_WIDTH="${GEA_RPIOS_FONT_VIEWPORT_WIDTH:-1072}"
export GEA_RPIOS_FONT_VIEWPORT_HEIGHT="${GEA_RPIOS_FONT_VIEWPORT_HEIGHT:-1448}"
export GEA_RPIOS_FONT_DEVICE_PIXEL_RATIO="${GEA_RPIOS_FONT_DEVICE_PIXEL_RATIO:-2}"

mkdir -p /gea/app /gea/shim
tar -C /app --exclude=./{node_modules,dist,.gea} -c . | tar -C /gea/app -x
ln -s /gea/node_modules /gea/app/node_modules

read -ra sdl_flags < <("$GEA_SDL2_CONFIG" --cflags)
"$CC" -O3 -Wall -Wextra -shared -fPIC "${sdl_flags[@]}" \
  -o /gea/shim/libSDL2.so /target/shim/kobo_sdl2.c
"$CC" -O3 -Wall -Wextra -c -o /gea/shim/epaper_hook.o /target/shim/epaper_hook.c

cd /gea/app
id="$(node -p 'require("./package.json").gea.id')"
./node_modules/.bin/gea build --target raspberry-pi-os

bundle="/dist/$id"
rm -rf "$bundle"
mkdir -p "$bundle/lib"
cp /target/start.sh "$bundle/"
[[ -f /app/kobo.env ]] && cp /app/kobo.env "$bundle/"
arm-linux-gnueabihf-strip -o "$bundle/app" "dist/raspberry-pi-os/$id/$id"
qemu-arm "$loader" --library-path /gea/shim --list "$bundle/app" \
  | awk '$2 == "=>" { print $3 }' \
  | xargs cp --dereference --target-directory="$bundle/lib"
cp --dereference "$loader" "$bundle/lib/"

needed="$(readelf --dynamic "$bundle/app" "$bundle"/lib/* | sed -n 's/.*(NEEDED).*\[\(.*\)\]/\1/p' | sort -u)"
for library in $needed; do
  [[ -f "$bundle/lib/$library" ]] || { echo "The bundle is missing $library" >&2; exit 1; }
done

tar -C /dist -czf "$bundle.tgz" "$id"
du -sh "$bundle" "$bundle.tgz"
