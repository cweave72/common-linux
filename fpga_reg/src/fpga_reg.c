/*******************************************************************************
 *  @file: fpga_reg.c
 *
 *  @brief: Library for register-level FPGA access.
*******************************************************************************/
#include <sys/mman.h>
#include <unistd.h>
#include <errno.h>
#include "logprint.h"
#include "fpga_reg.h"

/** @brief Pointer to the register at offset from the register base. */
#define REG_ADDR(reg, offset)\
    ((volatile uint32_t *)((uint8_t *)(reg)->map_base + \
        (reg)->reg_offset + (offset)))

/******************************************************************************
    check_access
*//**
    @brief Checks that an access of len words at offset is aligned and stays
    in the register space.
    @return -EINVAL on error.
******************************************************************************/
static int
check_access(fpga_reg_t *reg, uint32_t offset, uint32_t len, bool keyhole)
{
    uint64_t end;

    if ((offset & 0x3) != 0)
    {
        LOGPRINT_ERROR("offset must be 32-bit aligned (0x%08x).\n", offset);
        return -EINVAL;
    }

    if (len == 0)
    {
        LOGPRINT_ERROR("len must be 1 or more.\n");
        return -EINVAL;
    }

    /* Keyhole access uses one register. Use 64 bits to prevent overflow. */
    end = (uint64_t)offset + (keyhole ? 1 : (uint64_t)len) * 4;
    if (end > reg->size)
    {
        LOGPRINT_ERROR("Access would over-run register space: "
            "base_addr=0x%08x, size=%u, offset=0x%08x, len=%u, keyhole=%d\n",
            reg->base_addr,
            reg->size,
            offset,
            len,
            keyhole);
        return -EINVAL;
    }

    return 0;
}

/******************************************************************************
    [docimport fpga_reg_readArray32]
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
    bool keyhole)
{
    volatile uint32_t *reg_base;
    int ret;

    ret = check_access(reg, offset, len, keyhole);
    if (ret != 0)
    {
        return ret;
    }

    reg_base = REG_ADDR(reg, offset);

    for (uint32_t i = 0; i < len; i++)
    {
        dest[i] = reg_base[keyhole ? 0 : i];
    }

    return 0;
}

/******************************************************************************
    [docimport fpga_reg_writeArray32]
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
    bool keyhole)
{
    volatile uint32_t *reg_base;
    int ret;

    ret = check_access(reg, offset, len, keyhole);
    if (ret != 0)
    {
        return ret;
    }

    reg_base = REG_ADDR(reg, offset);

    for (uint32_t i = 0; i < len; i++)
    {
        reg_base[keyhole ? 0 : i] = src[i];
    }

    return 0;
}

/******************************************************************************
    [docimport fpga_reg_init_dev]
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
    uint32_t size)
{
    long page_size = sysconf(_SC_PAGESIZE);
    int err;

    /* Set safe values first. fpga_reg_deinit() can then run at any time. */
    reg->fd = -1;
    reg->map_base = MAP_FAILED;

    if (size == 0)
    {
        LOGPRINT_ERROR("size must be 1 or more.\n");
        return -EINVAL;
    }

    reg->base_addr = base_addr;
    reg->size = size;

    /* mmap needs a page-aligned offset. Map from the page that holds
       base_addr. Extend the length to a page boundary. */
    reg->page_base = (off_t)(base_addr & ~((uint32_t)page_size - 1));
    reg->reg_offset = base_addr - (uint32_t)reg->page_base;
    reg->map_size = (uint32_t)(((uint64_t)reg->reg_offset + size +
        page_size - 1) & ~((uint64_t)page_size - 1));

    reg->fd = open(dev, O_RDWR | O_SYNC);
    if (reg->fd == -1)
    {
        err = errno;
        LOGPRINT_ERROR("Error opening %s: %s.\n", dev, strerror(err));
        return -err;
    }

    reg->map_base = mmap(
        NULL,
        reg->map_size,
        PROT_READ | PROT_WRITE,
        MAP_SHARED,
        reg->fd,
        reg->page_base);

    if (reg->map_base == MAP_FAILED)
    {
        err = errno;
        LOGPRINT_ERROR("Error on mmap (%s): base_addr=0x%08x, size=%u, "
            "map_size=%u, page_base=0x%08x\n",
            strerror(err), base_addr, size, reg->map_size,
            (unsigned int)reg->page_base);
        fpga_reg_deinit(reg);
        return -err;
    }

    LOGPRINT_DEBUG("Mapped memory:\n"
        "   dev=%s\n"
        "   base_addr=0x%08x, size=%u\n"
        "   page_base=0x%08x, map_size=%u\n",
        dev, base_addr, size, (unsigned int)reg->page_base, reg->map_size);

    return 0;
}

/******************************************************************************
    [docimport fpga_reg_init]
*//**
    @brief Initializes an fpga_reg object for use. Maps /dev/mem.
    @param[in] reg  fpga_reg_t object (uninitialized).
    @param[in] base_addr  Register base address.
    @param[in] size  Register space size (bytes).
    @return 0 on success, negative errno on error.
******************************************************************************/
int
fpga_reg_init(fpga_reg_t *reg, uint32_t base_addr, uint32_t size)
{
    return fpga_reg_init_dev(reg, "/dev/mem", base_addr, size);
}

/******************************************************************************
    [docimport fpga_reg_deinit]
*//**
    @brief Un-initializes an fpga_reg object.
    @param[in] reg  fpga_reg_t object.
******************************************************************************/
void
fpga_reg_deinit(fpga_reg_t *reg)
{
    if (reg->map_base != MAP_FAILED)
    {
        munmap(reg->map_base, reg->map_size);
        reg->map_base = MAP_FAILED;
    }
    if (reg->fd != -1)
    {
        close(reg->fd);
        reg->fd = -1;
    }
}
