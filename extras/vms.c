/*
 * OpenVMS implementation of the subset of the libltdl API used by
 * unixODBC, using dlopen() from the C RTL.
 */

#include <config.h>
#include <stddef.h>
#include <dlfcn.h>

int lt_dlinit (void)
{
    return 0;
}

void * lt_dlopen (const char *filename)
{
    if ( filename == NULL )
    {
        return NULL;
    }

    return dlopen( filename, 0 );
}

int lt_dlclose (void *handle)
{
    if ( handle == NULL )
    {
        return 0;
    }

    return dlclose( handle );
}

void * lt_dlsym (void *handle, const char *name)
{
    if ( handle == NULL || name == NULL )
    {
        return NULL;
    }

    return dlsym( handle, name );
}

const char *lt_dlerror (void)
{
    return dlerror();
}
