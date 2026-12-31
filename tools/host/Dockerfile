# Linux x86_64 build environment for Sundance on a macOS host (via Colima/Docker).
# Everything Sundance's build needs that macOS lacks: Legacy iOS Kit's Linux binaries
# (img4, iBoot64Patcher, KPlooshFinder, hfsplus...), Theos' Linux clang/ldid, and the
# usual Debian packages from `./ios6 check`. Build/flash over USB is NOT done here.
FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends \
      git curl python3 python3-venv python3-pip \
      libarchive-tools xz-utils openssh-client libusbmuxd-tools usbmuxd \
      iproute2 kmod xxd openssl ca-certificates file sudo \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /work
