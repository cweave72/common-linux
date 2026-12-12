# fpga_reg command line tool.
# The target name must be unique in the project. The library already uses
# "fpga_reg", so the target is "fpga_reg_tool". OUTPUT_NAME sets the file name.
add_executable(fpga_reg_tool main.c)

set_target_properties(fpga_reg_tool PROPERTIES OUTPUT_NAME fpga_reg)

target_link_libraries(fpga_reg_tool PRIVATE fpga_reg)

# "cmake --install" copies the tool to <prefix>/bin. The Yocto cmake class
# uses this step to fill the package.
install(TARGETS fpga_reg_tool RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
