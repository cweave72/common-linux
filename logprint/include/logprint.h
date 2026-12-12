/*******************************************************************************
 *  @file: logprint.h
 *   
 *  @brief: Header for log printing.
*******************************************************************************/
#ifndef LOGPRINT_H
#define LOGPRINT_H

#include <stdio.h>
#include <string.h>

/** @note  Use a preprocessor trick in which function-like macros are not
   expanded unless they are followed by their argument parenthesis (). For
   example, LOGPRINT_LEVEL_INFO does not expand to 3 however,
            LOGPRINT_LEVEL_INFO() does.
   This is required for compile-time conversion of level to corresponding
   string constant via LOGPRINT_LEVEL_TO_STR() in LOGPRINT_BASE().
*/
#define EVAL(level)     level ()

#define LOGPRINT_LEVEL_CRITICAL()  0
#define LOGPRINT_LEVEL_ERROR()     1
#define LOGPRINT_LEVEL_WARNING()   2
#define LOGPRINT_LEVEL_INFO()      3
#define LOGPRINT_LEVEL_DEBUG()     4

#define LOGPRINT_LEVEL_CRITICAL_STR  "CRITICAL"
#define LOGPRINT_LEVEL_ERROR_STR     "ERROR"
#define LOGPRINT_LEVEL_WARNING_STR   "WARNING"
#define LOGPRINT_LEVEL_INFO_STR      "INFO"
#define LOGPRINT_LEVEL_DEBUG_STR     "DEBUG"

#define LOGPRINT_LEVEL_TO_STR(level)    level ## _STR

/** @brief The default log print level, if not specified. */
#ifndef LOGPRINT_LEVEL
#define LOGPRINT_LEVEL  LOGPRINT_LEVEL_INFO
#endif

#ifndef LOGPRINT_FUNC
#define LOGPRINT_FUNC   printf
#endif

#define LOGPRINT        LOGPRINT_FUNC

/******************************************************************************
    basename
*//**
    @brief Returns the basename of a file path. 
    Input:  /path/to/source.c   Output: source.c
******************************************************************************/
static inline const char *
basename(const char *file)
{
    const char *tok;
    const char *base;

    tok = strrchr(file, '/');
    base = tok ? tok + 1 : file;
    return base;
}

#define LOGPRINT_BASE(level, fmt, ...) \
if (EVAL(level) <= EVAL(LOGPRINT_LEVEL))   \
{                                          \
    LOGPRINT_FUNC("[%-5s %s(%u)] " fmt,    \
        LOGPRINT_LEVEL_TO_STR(level),      \
        basename(__FILE__),                \
        __LINE__,                          \
        ##__VA_ARGS__);                    \
}

#define LOGPRINT_DEBUG(fmt, ...) \
    LOGPRINT_BASE(LOGPRINT_LEVEL_DEBUG, fmt, ##__VA_ARGS__)

#define LOGPRINT_INFO(fmt, ...) \
    LOGPRINT_BASE(LOGPRINT_LEVEL_INFO, fmt, ##__VA_ARGS__)

#define LOGPRINT_WARNING(fmt, ...) \
    LOGPRINT_BASE(LOGPRINT_LEVEL_WARNING, fmt, ##__VA_ARGS__)

#define LOGPRINT_ERROR(fmt, ...) \
    LOGPRINT_BASE(LOGPRINT_LEVEL_ERROR, fmt, ##__VA_ARGS__)

#define LOGPRINT_CRITICAL(fmt, ...) \
    LOGPRINT_BASE(LOGPRINT_LEVEL_CRITICAL, fmt, ##__VA_ARGS__)

#endif
