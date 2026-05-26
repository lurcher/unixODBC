#define UNIXODBC
#define HAVE_PWD_H 1
#if __VMS_VER >= 70000000
#define HAVE_STRCASECMP 1
#define HAVE_STRNCASECMP 1
#define HAVE_STDARG_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_STRINGS_H 1
#define HAVE_TIME_H 1
#define HAVE_DTIME 1
#define HAVE_SYS_TIME_H 1
#define HAVE_SYS_TYPES_H 1
#define HAVE_INTTYPES_H 1
#define HAVE_GETTIMEOFDAY 1
#define HAVE_UNISTD_H 1
#endif
/* stdint.h added in a recent CRTL update */
#if __CRTL_VER >= 80500000
#define HAVE_STDINT_H 1
#endif
/* In VSI C, and IA64 VSI C++, sizeof(long) is 4. However, in
 * VSI Clang and VSI C++ for X86, sizeof(long) is 8.
 * It's on the TODO list to make UnixODBC agnostic to sizeof(long)
 */
#define SIZEOF_LONG_INT 4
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
char* getvmsenv (char* symbol);
#include "ltdl.h"
#define PORTABLE_DESTRUCTOR
