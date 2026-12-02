/* VMS versions of ltdl.h - code in extras/vms.c */
int lt_dlinit(void);
int to_vms_callback(char *name, int type);
void * lt_dlopen (const char *filename);
int lt_dlclose (void *handle);
void * lt_dlsym (void *handle, const char *name);
const char *lt_dlerror (void);
int lt_dladdsearchdir (const char *search_dir);

