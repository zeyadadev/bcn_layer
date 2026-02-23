# bcn_layer

A Vulkan layer that can decompress on the fly BC1-7 textures on unsupported hardware using Granite compute shaders.

# Build and Install

## Prerequisites

```bash
sudo apt update
sudo apt install glslc xxd
```

## Build (native aarch64)

```bash
make clean
make -j"$(nproc)"
```

## Install (aarch64)

```bash
sudo make install-aarch64
```

## Verify

```bash
ls -l /usr/lib/aarch64-linux-gnu/libbcn_layer.so
ls -l /usr/share/vulkan/implicit_layer.d/libbcn_layer.aarch64.json
grep -n '"api_version"' /usr/share/vulkan/implicit_layer.d/libbcn_layer.aarch64.json
```

## If `build/` is committed

If `build/` is part of the patch, make sure it is user-owned before regenerating files locally:

```bash
sudo chown -R "$USER:$USER" build 2>/dev/null || true
make build/libbcn_layer.aarch64.json TARGET_ARCH=aarch64
make build/libbcn_layer.armhf.json TARGET_ARCH=armhf
```

# External Projects

Granite: https://github.com/Themaister/Granite/tree/master
