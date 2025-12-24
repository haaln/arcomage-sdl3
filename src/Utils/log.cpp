#include "log.h"
#include "stdio.h"
#include <cstdarg>

#define NRM "\x1B[0m"

#define BLK "\x1B[30m"
#define RED "\x1B[31m"
#define GRN "\x1B[32m"
#define YEL "\x1B[33m"
#define BLU "\x1B[34m"
#define MAG "\x1B[35m"
#define CYN "\x1B[36m"
#define WHT "\x1B[37m"

#define BLK_BG "\x1B[40m"
#define RED_BG "\x1B[41m"
#define GRN_BG "\x1B[42m"
#define YEL_BG "\x1B[43m"
#define BLU_BG "\x1B[44m"
#define MAG_BG "\x1B[45m"
#define CYN_BG "\x1B[46m"
#define WHT_BG "\x1B[47m"

#define BOLD  "\x1B[1m"
#define ULINE "\x1B[4m"

extern "C" {

// TODO:: add functionality to be able to different outputs, stderr/files etc...

static int log_printf(const char *level, const char *format, va_list args)
{
    if(int err = fprintf(stdout, "[%s] ", level) < 0) {
        return err;
    }
    return vfprintf(stdout, format, args);
}

void __log_debug(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    log_printf(CYN "DEBUG" NRM, format, args);
    va_end(args);
}

void __log_info(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    log_printf(GRN "INFO" NRM, format, args);
    va_end(args);
    return;
}

void __log_warn(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    log_printf(YEL "WARN" NRM, format, args);
    va_end(args);
    return;
}

void __log_error(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    log_printf(RED "ERROR" NRM, format, args);
    va_end(args);
    return;
}

void __log_critical(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    log_printf(BOLD RED "CRITICAL" NRM, format, args);
    va_end(args);
    return;
}

} // extern "C"
