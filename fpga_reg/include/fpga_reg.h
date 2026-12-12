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
    uint32_t base_addr;     /**< Physical base address of the register space. */
    uint32_t size;          /**< Size of the register space (bytes). */
    off_t page_base;        /**< base_addr rounded down to a page boundary. */
    uint32_t reg_offset;    /**< base_addr - page_base. */
    int fd;
    void *map_base;         /**< Start of the mapping (maps page_base). */
    uint32_t map_size;      /**< Mapping size: reg_offset + size, page aligned. */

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
    fpga_reg_write32
*//**
    @brief Writes a 32-bit register.
    @param[in] reg  fpga_reg_t object.
    @param[in] offset  Register offset from base.
    @param[in] val  Value to write.
    @return -EINVAL on error.
    @note The compound literal (uint32_t){ (val) } holds val, so that the
    array function gets a pointer.
******************************************************************************/
#define fpga_reg_write32(reg, offset, val)\
    fpga_reg_writeArray32((reg), (offset), &(uint32_t){ (val) }, 1, true)

/******************************************************************************
    [docexport fpga_reg_readArray32]
*//**
    @brief Reads an array of 32-bit registers.
    @param[in] reg  fpga_reg_t object.
    @param[in] offset  Register offset from base.
    @param[in] dest  Destination array.
    @param[in] len  Number of words to read.
    @param[in] keyhole  Perform keyhold reads (do not increment offset).
    @return -EINVAL on error.
******************************************************************************/
int
fpga_reg_readArray32(
    fpga_reg_t *reg,
    uint32_t offset,
    uint32_t *dest,
    uint32_t len,
    bool keyhole);

/******************************************************************************
    [docexport fpga_reg_writeArray32]
*//**
    @brief Writes an array of 32-bit registers.
    @param[in] reg  fpga_reg_t object.
    @param[in] offset  Register offset from base.
    @param[in] src  Source array.
    @param[in] len  Number of words to write.
    @param[in] keyhole  Perform keyhole writes (do not increment offset).
    @return -EINVAL on error.
******************************************************************************/
int
fpga_reg_writeArray32(
    fpga_reg_t *reg,
    uint32_t offset,
    const uint32_t *src,
    uint32_t len,
    bool keyhole);

/******************************************************************************
    [docexport fpga_reg_init_dev]
*//**
    @brief Initializes an fpga_reg object with a specified device or file.
    @param[in] reg  fpga_reg_t object (uninitialized).
    @param[in] dev  Path of the device or file to map (e.g. /dev/mem).
    @param[in] base_addr  Register base address (offset in dev).
    @param[in] size  Register space size (bytes).
    @return 0 on success, negative errno on error.
******************************************************************************/
int
fpga_reg_init_dev(
    fpga_reg_t *reg,
    const char *dev,
    uint32_t base_addr,
    uint32_t size);

/******************************************************************************
    [docexport fpga_reg_init]
*//**
    @brief Initializes an fpga_reg object for use. Maps /dev/mem.
    @param[in] reg  fpga_reg_t object (uninitialized).
    @param[in] base_addr  Register base address.
    @param[in] size  Register space size (bytes).
    @return 0 on success, negative errno on error.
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
