FROM node:24-slim

RUN dpkg --add-architecture armhf \
  && apt-get update \
  && apt-get install -y --no-install-recommends \
    ca-certificates file pkg-config qemu-user g++-arm-linux-gnueabihf clang-19 \
    libcurl4-openssl-dev:armhf libfreetype-dev:armhf libstdc++6:armhf

# Bookworm's GCC 12 rejects the generated C++. Clang reads its target from the name it is called by.
RUN ln -s /usr/bin/clang-19 /usr/local/bin/armv7-linux-gnueabihf-clang \
  && ln -s /usr/bin/clang++-19 /usr/local/bin/armv7-linux-gnueabihf-clang++

# GeaStack's compiler runs plain clang++ to read native types, which must have the Kobo's 32-bit sizes.
RUN printf '#!/bin/sh\nexec armv7-linux-gnueabihf-clang++ "$@"\n' > /usr/local/bin/clang++ \
  && chmod +x /usr/local/bin/clang++

# Only SDL's headers. The shim provides the library itself.
RUN cd /tmp \
  && apt-get download libsdl2-dev:armhf \
  && dpkg-deb -x libsdl2-dev_*.deb /opt/sdl2 \
  && rm libsdl2-dev_*.deb

RUN npm install --prefix /gea @geastack/cli@0.1.150 @geastack/core@0.1.98 @geastack/linux@0.1.13
