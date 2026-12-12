/*******************************************************************************
 *  @file: fpga_reg.h
 *   
 *  @brief: Header defining FPGA register-based access object.
*******************************************************************************/
#ifndef FPGA_REG_H
#define FPGA_REG_H

#include <stdint.h>
#include <stdbool.h>
#include <fcntl.h>
#include <stdlib.h>

/** @brief FPGA register object.
*/
typedef struct fpga_reg_t
{
    uint32_t base_addr;
    uint32_t size;
    off_t page_base;    
    int fd;
    void *map_base;
    uint32_t map_mask;
    uint32_t map_size;

} fpga_reg_t;

/******************************************************************************
    fpga_reg_read32
*//**
    @brief Reads a 32-bit register.
    @param[in] reg  fpga_reg_t object.
    @param[in] offset  Register offset from base.
    @param[out] val  The value read.
    @return -EINVAL on error.
******************************************************************************/
#define fpga_reg_read32(reg, offset, val)\
    fpga_reg_readArray32((reg), (offset), (val), 1, true)

/******************************************************************************
    [docexport fpga_reg_write32]
*//**
    @brief Writes a 32-bit register.
    @param[in] reg  fpga_reg_t object.
    @param[in] offset  Register offset from base.
    @param[in] val  Value to write.
    @return -EINVAL on error.
******************************************************************************/
int
fpga_reg_write32(fpga_reg_t *reg, uint32_t offset, uint32_t val);

/******************************************************************************
    [docexport fpga_reg_init]
*//**
    @brief Initializes an fpga_reg object for use.
    @param[in] reg  fpga_reg_t object (uninitialized).
    @param[in] base_addr  Register base address.
    @param[in] size  Regiser space size. If not a power of 2, will be rounded up
    to the next power of 2.
******************************************************************************/
int
fpga_reg_init(fpga_reg_t *reg, uint32_t base_addr, uint32_t size);

/******************************************************************************
    [docexport fpga_reg_deinit]
*//**
    @brief Un-initializes an fpga_reg object.
    @param[in] reg  fpga_reg_t object.
******************************************************************************/
void
fpga_reg_deinit(fpga_reg_t *reg);
#endif
