/* Optional local filesystem backend for file DSNs. */
#include <config.h>
#ifdef ENABLE_ATOMIC_FILE_DSN
#include <odbcinstext.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/xattr.h>
#include <unistd.h>
#include "atomic_file_dsn.h"

#ifdef USE_LL_FIO
#error Atomic file DSNs require the stdio INI backend
#endif

static int file_dsn_path( const char *name, char *path, size_t size )
{
    char dir[ ODBC_FILENAME_MAX + 1 ] = "";
    size_t len;
    int n;

    if ( !name || !*name )
        return 0;
    if ( *name != '/' && !_odbcinst_FileINI( dir ))
        return 0;
    len = strlen( name );
    n = snprintf( path, size, "%s%s%s%s", dir, *name == '/' ? "" : "/", name,
            len >= 4 && !strcmp( name + len - 4, ".dsn" ) ? "" : ".dsn" );
    return n > 0 && (size_t) n < size;
}

/* Replacement changes the inode. Restrict this backend to ordinary files
 * whose metadata we can preserve and directories we can lock. */
int __update_file_dsn( const char *name, int (*edit)( HINI, void * ), void *data )
{
    char path[ ODBC_FILENAME_MAX + 1 ], temp[ ODBC_FILENAME_MAX + 1 ];
    char *slash;
    struct stat st;
    HINI ini = NULL;
    int dir, fd = -1, exists, ok = 0;
    FILE *stream;

    if ( !file_dsn_path( name, path, sizeof( path )))
        return 0;
    slash = strrchr( path, '/' );
    if ( !slash || (size_t)(slash - path) + sizeof( "/.odbc-XXXXXX" ) > sizeof( temp ))
        return 0;
    *slash = 0;
    dir = open( *path ? path : "/", O_RDONLY | O_DIRECTORY | O_CLOEXEC );
    strcpy( temp, path );
    *slash = '/';
    if ( dir < 0 )
        return 0;
    strcat( temp, "/.odbc-XXXXXX" );

    /* Lock an identity which survives rename. Independent opens also
     * exclude other threads using either copy of the installer. */
    if ( flock( dir, LOCK_EX ) != 0 )
        goto done;
    exists = lstat( path, &st ) == 0;
    if ( !exists && errno != ENOENT )
        goto done;
    if ( exists && ( !S_ISREG( st.st_mode ) || st.st_nlink != 1 ||
            st.st_uid != geteuid() || (st.st_mode & 07000) ||
            access( path, W_OK ) || listxattr( path, NULL, 0 ) != 0 ))
        goto done;

    if ( iniOpen( &ini, exists ? path : NULL, "#;", '[', ']', '=', FALSE ) != INI_SUCCESS )
        goto done;
    if ( !edit( ini, data ))
        goto done;

    fd = mkstemp( temp );
    if ( fd < 0 )
        goto done;
    stream = fdopen( fd, "w" );
    if ( !stream )
    {
        close( fd );
        goto discard;
    }
    ok = _iniDump( ini, stream ) == INI_SUCCESS && !ferror( stream ) &&
            fflush( stream ) == 0;
    if ( exists && ok )
        ok = fchown( fd, (uid_t) -1, st.st_gid ) == 0 &&
                fchmod( fd, st.st_mode & 0777 ) == 0;
    if ( fclose( stream ) != 0 )
        ok = 0;
    if ( ok && rename( temp, path ) == 0 )
        goto done;
discard:
    ok = 0;
    unlink( temp );
done:
    if ( ini )
        iniClose( ini );
    close( dir );
    return ok;
}
#endif
