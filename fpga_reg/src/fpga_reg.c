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

#define REG_ADDR(reg, offset)\
    (volatile uint32_t *)((uint8_t *)(reg)->map_base + (offset));

/******************************************************************************
    next_pow2
*//**
    @brief Round the input up to the next power of 2.
******************************************************************************/
static uint32_t
next_pow2(uint32_t x)
{
    if (x == 0) return 1;

    x--;
    x |= x >> 1;
    x |= x >> 2;
    x |= x >> 4;
    x |= x >> 8;
    x |= x >> 16;
    return x + 1;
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
    off_t page_offset;
    volatile uint32_t *reg_base;

    if (offset & 0x3 != 0)
    {
        LOGPRINT_ERROR("offset must be 32-bit aligned (0x%08x).", offset);
        return -EINVAL;
    }

    /* Check that the length will not extend past the register space. */
    if (!keyhole)
    {
        uint32_t end_req_addr = reg->base_addr + offset + (len-1)*4;
        uint32_t end_addr = reg->base_addr + reg->map_size - 4;

        if (end_req_addr > end_addr)
        {
            LOGPRINT_ERROR("Read would over-run register space: "
                "base_addr=0x%08x, offset=%u, len=%u, "
                "map_size=%u, end_req_addr=0x%08x, end_addr=0x%08x",
                reg->base_addr, 
                offset,
                len,
                reg->map_size,
                end_req_addr,
                end_addr);
            return -EINVAL;
        }
    }

    /* Compute the initial offset. */
    page_offset = (reg->base_addr + offset) & reg->map_mask;
    reg_base = REG_ADDR(reg, page_offset);

    for (uint32_t i = 0; i < len; i++)
    {
        dest[i] = reg_base[i*4];
    }

    return 0;
}

///******************************************************************************
//    [docimport fpga_reg_read32]
//*//**
//    @brief Reads a 32-bit register.
//    @param[in] reg  fpga_reg_t object.
//    @param[in] offset  Register offset from base.
//    @param[out] val  The value read.
//    @return -EINVAL on error.
//******************************************************************************/
//int
//fpga_reg_read32(fpga_reg_t *reg, uint32_t offset, uint32_t *val)
//{
//    off_t page_offset;
//    volatile uint32_t *reg;
//
//    if (offset & 0x3 != 0)
//    {
//        LOGPRINT_ERROR("offset must be 32-bit aligned (0x%08x).", offset);
//        return -EINVAL;
//    }
//
//    page_offset = (reg->base_addr + offset) & reg->map_mask;
//
//    /* Build the pointer to the requested memory. */
//    reg = REG_ADDR(reg, page_offset);
//    *val = reg[0];
//    return 0;
//}

/******************************************************************************
    [docimport fpga_reg_write32]
*//**
    @brief Writes a 32-bit register.
    @param[in] reg  fpga_reg_t object.
    @param[in] offset  Register offset from base.
    @param[in] val  Value to write.
    @return -EINVAL on error.
******************************************************************************/
int
fpga_reg_write32(fpga_reg_t *reg, uint32_t offset, uint32_t val)
{
    off_t page_offset;
    volatile uint32_t *_reg;

    if (offset & 0x3 != 0)
    {
        LOGPRINT_ERROR("offset must be 32-bit aligned (0x%08x).", offset);
        return -EINVAL;
    }

    page_offset = (reg->base_addr + offset) & reg->map_mask;

    /* Build the pointer to the requested memory. */
    _reg = REG_ADDR(reg, page_offset);
    _reg[0] = val;
    return 0;
}

/******************************************************************************
    [docimport fpga_reg_init]
*//**
    @brief Initializes an fpga_reg object for use.
    @param[in] reg  fpga_reg_t object (uninitialized).
    @param[in] base_addr  Register base address.
    @param[in] size  Regiser space size. If not a power of 2, will be rounded up
    to the next power of 2.
******************************************************************************/
int
fpga_reg_init(fpga_reg_t *reg, uint32_t base_addr, uint32_t size)
{
    uint32_t size_nextPow2 = next_pow2(size);
    
    reg->fd = open("/dev/mem", O_RDWR | O_SYNC);
    if (reg->fd == -1)
    {
        LOGPRINT_ERROR("Error opening /dev/mem. (%d).", reg->fd);
        return -1;
    }

    reg->size = size;
    reg->map_size = size_nextPow2;
    reg->map_mask = reg->map_size - 1;
    reg->base_addr = base_addr;

    /* Create page base and offset. */
    reg->page_base = base_addr & (~reg->map_mask);

    /* Now mmap the address in memory. */
    reg->map_base = mmap(
        NULL,
        reg->map_size,
        PROT_READ | PROT_WRITE,
        MAP_SHARED,
        reg->fd,
        reg->page_base);

    if (reg->map_base == MAP_FAILED)
    {
        perror("mmap");
        fpga_reg_deinit(reg);
        LOGPRINT_ERROR("Error on mmap: base_addr=0x%08x, size=%u, "
            "map_size=%u; page_base=0x%08x",
            base_addr, size, reg->map_size, (unsigned int)reg->page_base);
        return -1;
    }

    LOGPRINT_INFO("Mapped memory:\n"
        "   base_addr=0x%08x\n"
        "   size=%u, size_aligned=%u\n"
        "   page_base=0x%08x\n",
        base_addr, size, reg->map_size, (unsigned int)reg->page_base);

    return 0;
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
    }
    close(reg->fd);
}
