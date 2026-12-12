# fpga_reg

Static library and command line tool for 32-bit register access.
The library maps a register space from `/dev/mem` (or another device or file)
with `mmap`.

## Library

Header: `include/fpga_reg.h`. CMake target: `fpga_reg`.

| Function or macro         | Description                                            |
|---------------------------|--------------------------------------------------------|
| `fpga_reg_init()`         | Map a register space from `/dev/mem`                   |
| `fpga_reg_init_dev()`     | Map a register space from a specified device or file   |
| `fpga_reg_deinit()`       | Remove the mapping and close the device                |
| `fpga_reg_read32()`       | Read one register (macro)                              |
| `fpga_reg_write32()`      | Write one register (macro)                             |
| `fpga_reg_readArray32()`  | Read consecutive registers, or one register (keyhole)  |
| `fpga_reg_writeArray32()` | Write consecutive registers, or one register (keyhole) |

Offsets are relative to the base address and must be 32-bit aligned.
The functions return `-EINVAL` if an access is not aligned or goes past the
register space.

## Tool

Source: `tool/main.c`. Output: `build/fpga_reg/tool/fpga_reg`.

| CMake option          | Default | Description                         |
|-----------------------|---------|-------------------------------------|
| `FPGA_REG_BUILD_TOOL` | `ON`    | Build the `fpga_reg` tool           |

The `fpga-reg` recipe in meta-pluto-platform builds the tool and installs it
in all Pluto images.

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
Run the commands from the repository root.

```
truncate -s 8K /tmp/regs.bin
build/fpga_reg/tool/fpga_reg -d /tmp/regs.bin 0x1004 0xdeadbeef
build/fpga_reg/tool/fpga_reg -d /tmp/regs.bin -n 4 0x1000
xxd -s 0x1000 -l 16 /tmp/regs.bin
```
