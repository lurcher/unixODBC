#define UNIXODBC
#define HAVE_PWD_H 1

/* Features in 7.0 at least -- many were added earlier */
#if __VMS_VER >= 70000000
#define HAVE_STRCASECMP 1
#define HAVE_STRNCASECMP 1
#define HAVE_STDARG_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_STRINGS_H 1
#define HAVE_TIME_H 1
#define HAVE_SYS_TIME_H 1
#define HAVE_SYS_TYPES_H 1
#define HAVE_SYS_STAT_H 1
#define HAVE_INTTYPES_H 1
#define HAVE_STDDEF_H 1
#define HAVE_LIMITS_H 1
#define HAVE_LOCALE_H 1
#define HAVE_GETTIMEOFDAY 1
#define HAVE_UNISTD_H 1
#define HAVE_STRTOL 1
#define HAVE_SETLOCALE 1
#define HAVE_PTRDIFF_T 1
#define HAVE_LIBPTHREAD 1
#endif

/* Iconv family added in V6.2 */
#define HAVE_ICONV 1
#define HAVE_NL_LANGINFO 1
#define HAVE_LANGINFO_H 1
#define HAVE_LANGINFO_CODESET 1
#define ICONV_CONST
#define ASCII_ENCODING "auto-search"
#define UNICODE_ENCODING "auto-search"

#if __CRTL_VER >= 70312000
#define HAVE_SNPRINTF 1
#define HAVE_VSNPRINTF 1
/* "long long" existed earlier, but not with C99 printf support */
#define HAVE_LONG_LONG 1
#endif

/* CTRL 8.05 added C99 stdint.h, and strtoll */
#if __CRTL_VER >= 80500000
#define HAVE_STDINT_H 1
#endif

/* In VSI C, and IA64 VSI C++, sizeof(long) is 4.
 * However, in VSI Clang and VSI C++ for X86, sizeof(long) is 8.
 *
 * Currently, UnixODBC is not agnostic to sizeof(long), we hope
 * to fix that in future, so that all OpenVMS compilers generate
 * the same size and layout of types. But for now, we only support
 * the sizeof(long)==4 compilers in UnixODBC.
 */
#define SIZEOF_LONG_INT 4

/* f128 long double supported on IA64 but not X86 */
#ifndef __x86_64
#define HAVE_LONG_DOUBLE 1
#endif

#define UNIXODBC_SOURCE
#define readonly __readonly
#define DEFLIB_PATH "ODBC_LIBDIR:[LIB]"
#define SYSTEM_LIB_PATH "ODBC_LIBDIR:[LIB]"
#define SHLIBEXT ".exe"
#define PREFIX "ODBC_LIBDIR:"
#define EXEC_PREFIX "ODBC_LIBDIR:[BIN]"
#define BIN_PREFIX "ODBC_LIBDIR:[BIN]"
#define INCLUDE_PREFIX "ODBC_LIBDIR:[INCLUDE]"
#define LIB_PREFIX "ODBC_LIBDIR:[ETC]"
#define SYSTEM_FILE_PATH "ODBC_LIBDIR:[ETC]"
#include "ltdl.h"
#define PORTABLE_DESTRUCTOR
