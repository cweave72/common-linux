# common-linux

Common Linux libraries and tools for the Pluto platform
([meta-pluto-platform](https://github.com/cweave72/meta-pluto-platform)).
The code builds for desktop Linux and for ARM Linux.

## Contents

| Directory        | Type                       | Description                                          |
|------------------|----------------------------|------------------------------------------------------|
| `fpga_reg/`      | Static library             | Maps a register space (`/dev/mem`) and reads or writes 32-bit registers |
| `fpga_reg/tool/` | Executable (`fpga_reg`)    | Command line tool for register access (similar to `devmem`) |
| `logprint/`      | Header-only library        | Log print macros                                     |

Layout rule: a tool that uses one library goes in `<library>/tool/`.
An application that uses more libraries goes in `apps/`.

## Build (desktop)

```
cmake -S . -B build
cmake --build build
```

Output: `build/fpga_reg/tool/fpga_reg`.

| CMake option          | Default | Description                         |
|-----------------------|---------|-------------------------------------|
| `FPGA_REG_BUILD_TOOL` | `ON`    | Build the `fpga_reg` tool           |

## Build (Pluto)

The `fpga-reg` recipe in meta-pluto-platform builds the tool and installs it
in all Pluto images.

## fpga_reg tool

```
fpga_reg [OPTIONS] ADDR [VALUE]
```

| Argument or option | Description                                        |
|--------------------|----------------------------------------------------|
| `ADDR`             | Address, 32-bit aligned (hex `0x...` or decimal)   |
| `VALUE`            | Write `VALUE` to `ADDR`. Without `VALUE`: read     |
| `-n COUNT`         | Read `COUNT` consecutive words                     |
| `-k`               | Keyhole: read `COUNT` words from the same `ADDR`   |
| `-d DEV`           | Device or file to map (default: `/dev/mem`)        |
| `-v`               | Show the access on stderr                          |
| `-h`               | Show the help                                      |

Examples (Pluto, as root):

```
fpga_reg 0xF8000530              # Read one register
fpga_reg 0xFFFF0000 0xcafef00d   # Write one register
fpga_reg -n 4 0x79020000         # Read four consecutive registers
```

Exit codes: 0 = success, 1 = access error, 2 = command line error.

### Test without hardware

Use `-d` to map a file instead of `/dev/mem`. Root is not necessary.

```
truncate -s 8K /tmp/regs.bin
build/fpga_reg/tool/fpga_reg -d /tmp/regs.bin 0x1004 0xdeadbeef
build/fpga_reg/tool/fpga_reg -d /tmp/regs.bin -n 4 0x1000
xxd -s 0x1000 -l 16 /tmp/regs.bin
```
