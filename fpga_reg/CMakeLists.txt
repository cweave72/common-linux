add_library(
    fpga_reg
    STATIC
    src/fpga_reg.c
)

target_include_directories(
    fpga_reg
    PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_link_libraries(
    fpga_reg
    PRIVATE
    logprint
)
