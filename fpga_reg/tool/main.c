/*******************************************************************************
 *  @file: main.c
 *
 *  @brief: fpga_reg command line tool. Reads and writes 32-bit registers
 *  with the fpga_reg library (devmem-like).
*******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include "fpga_reg.h"

/** @brief Maximum number of words for one read (-n). */
#define MAX_COUNT   0x100000u

/** @brief Exit codes. */
#define EXIT_ACCESS 1   /**< Device, mmap, or access error. */
#define EXIT_USAGE  2   /**< Invalid command line. */

static void
usage(FILE *out)
{
    fprintf(out,
        "Read and write 32-bit registers through /dev/mem (or another device).\n"
        "Usage: fpga_reg [OPTIONS] ADDR [VALUE]\n"
        "    ADDR       Address, 32-bit aligned (hex 0x... or decimal).\n"
        "    VALUE      Write VALUE to ADDR. Without VALUE: read ADDR.\n"
        "Options:\n"
        "    -n COUNT   Read COUNT consecutive words (default: 1).\n"
        "    -k         Keyhole: read COUNT words from the same ADDR.\n"
        "    -d DEV     Device or file to map (default: /dev/mem).\n"
        "    -v         Verbose: show the access on stderr.\n"
        "    -h         Show this message.\n"
        "Output: one word: 0xVALUE. More words: 0xADDR: 0xVALUE per line.\n");
}

/******************************************************************************
    parse_u32
*//**
    @brief Converts a string (hex 0x... or decimal) to a uint32_t.
    @return true on success. false if the string is empty, has extra
    characters, or is out of range.
******************************************************************************/
static bool
parse_u32(const char *str, uint32_t *val)
{
    char *end;
    unsigned long long v;

    if (str[0] == '\0' || str[0] == '-')
    {
        return false;
    }

    errno = 0;
    v = strtoull(str, &end, 0);
    if (errno != 0 || *end != '\0' || v > UINT32_MAX)
    {
        return false;
    }

    *val = (uint32_t)v;
    return true;
}

int
main(int argc, char *argv[])
{
    const char *dev = "/dev/mem";
    uint32_t count = 1;
    bool keyhole = false;
    bool verbose = false;
    bool do_write = false;
    uint32_t addr;
    uint32_t value = 0;
    uint32_t size;
    uint32_t *buf;
    fpga_reg_t reg;
    int opt;
    int ret;

    while ((opt = getopt(argc, argv, "n:kd:vh")) != -1)
    {
        switch (opt)
        {
        case 'n':
            if (!parse_u32(optarg, &count) || count == 0 || count > MAX_COUNT)
            {
                fprintf(stderr, "ERROR: COUNT must be 1 to %u: %s\n",
                    MAX_COUNT, optarg);
                return EXIT_USAGE;
            }
            break;
        case 'k':
            keyhole = true;
            break;
        case 'd':
            dev = optarg;
            break;
        case 'v':
            verbose = true;
            break;
        case 'h':
            usage(stdout);
            return 0;
        default:
            usage(stderr);
            return EXIT_USAGE;
        }
    }

    /* Positional arguments: ADDR [VALUE]. */
    if (argc - optind < 1 || argc - optind > 2)
    {
        usage(stderr);
        return EXIT_USAGE;
    }

    if (!parse_u32(argv[optind], &addr))
    {
        fprintf(stderr, "ERROR: Invalid ADDR: %s\n", argv[optind]);
        return EXIT_USAGE;
    }
    if ((addr & 0x3) != 0)
    {
        fprintf(stderr, "ERROR: ADDR must be 32-bit aligned: 0x%08x\n", addr);
        return EXIT_USAGE;
    }

    if (argc - optind == 2)
    {
        if (!parse_u32(argv[optind + 1], &value))
        {
            fprintf(stderr, "ERROR: Invalid VALUE: %s\n", argv[optind + 1]);
            return EXIT_USAGE;
        }
        if (count != 1 || keyhole)
        {
            fprintf(stderr, "ERROR: -n and -k apply to reads only.\n");
            return EXIT_USAGE;
        }
        do_write = true;
    }

    /* Map only the words that the access uses. */
    size = (keyhole ? 1 : count) * 4;
    if ((uint64_t)addr + size > (uint64_t)UINT32_MAX + 1)
    {
        fprintf(stderr, "ERROR: Access goes past address 0xffffffff.\n");
        return EXIT_USAGE;
    }

    if (verbose)
    {
        fprintf(stderr, "dev=%s addr=0x%08x %s count=%u keyhole=%d\n",
            dev, addr, do_write ? "write" : "read", count, keyhole);
    }

    ret = fpga_reg_init_dev(&reg, dev, addr, size);
    if (ret != 0)
    {
        fprintf(stderr, "ERROR: Cannot map 0x%08x in %s: %s\n",
            addr, dev, strerror(-ret));
        return EXIT_ACCESS;
    }

    if (do_write)
    {
        ret = fpga_reg_write32(&reg, 0, value);
        fpga_reg_deinit(&reg);
        return (ret == 0) ? 0 : EXIT_ACCESS;
    }

    buf = malloc(count * sizeof(*buf));
    if (buf == NULL)
    {
        fprintf(stderr, "ERROR: Out of memory.\n");
        fpga_reg_deinit(&reg);
        return EXIT_ACCESS;
    }

    ret = fpga_reg_readArray32(&reg, 0, buf, count, keyhole);
    if (ret == 0)
    {
        if (count == 1)
        {
            printf("0x%08x\n", buf[0]);
        }
        else
        {
            for (uint32_t i = 0; i < count; i++)
            {
                printf("0x%08x: 0x%08x\n", addr + (keyhole ? 0 : i * 4), buf[i]);
            }
        }
    }

    free(buf);
    fpga_reg_deinit(&reg);
    return (ret == 0) ? 0 : EXIT_ACCESS;
}
