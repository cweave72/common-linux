cmake_minimum_required(VERSION 3.16)
project(common-linux C)

include(GNUInstallDirs)

# Use a 64-bit off_t on 32-bit targets (e.g. ARM). Physical addresses at or
# above 0x80000000 then stay positive as mmap offsets.
add_compile_definitions(_FILE_OFFSET_BITS=64)

add_subdirectory(fpga_reg)
add_subdirectory(logprint)
