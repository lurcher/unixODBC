#ifndef UNIXODBC_ATOMIC_FILE_DSN_H
#define UNIXODBC_ATOMIC_FILE_DSN_H

/* Private to libodbcinst and the copy linked into the driver manager.
 * The callback edits an in-memory INI only. It must not call the driver,
 * the UI or another installer operation. */
int __update_file_dsn( const char *name, int (*edit)( HINI, void * ), void *data );

#endif
