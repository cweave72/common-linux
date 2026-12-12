# common-linux

Common Linux libraries and tools for the Pluto platform
([meta-pluto-platform](https://github.com/cweave72/meta-pluto-platform)).
The code builds for desktop Linux and for ARM Linux.

## Contents

| Directory                | Type                  | Description                                                                      |
|--------------------------|-----------------------|----------------------------------------------------------------------------------|
| [`fpga_reg/`](fpga_reg/) | Static library + tool | Register access through `/dev/mem`. See [fpga_reg/README.md](fpga_reg/README.md) |
| `logprint/`              | Header-only library   | Log print macros                                                                 |

Layout rule: a tool that uses one library goes in `<library>/tool/`.
An application that uses more libraries goes in `apps/`.

## Build (desktop)

```
cmake -S . -B build
cmake --build build
```

The build directory has the same layout as the source tree.
Each library README gives its outputs and CMake options.

## Build (Pluto)

Recipes in meta-pluto-platform fetch this repository at a fixed commit
(`SRCREV`) and build it with the Yocto cross toolchain.
