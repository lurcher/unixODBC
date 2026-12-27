/**************************************************
 *
 **************************************************
 * This code was created by Peter Harvey @ CodeByDesign.
 * Released under LGPL 28.JAN.99
 *
 * Contributions from...
 * -----------------------------------------------
 * Peter Harvey		- pharvey@codebydesign.com
 **************************************************/
#include <config.h>
#include <odbcinstext.h>

#ifdef ENABLE_ATOMIC_FILE_DSN
#include "atomic_file_dsn.h"

struct file_change
{
    char *section, *key, *value;
};

static int edit_file_key( HINI ini, void *data )
{
    struct file_change *c = data;
    int section = iniObjectSeek( ini, c -> section ) == INI_SUCCESS;

    if ( !c -> key )
        return !section || iniObjectDelete( ini ) == INI_SUCCESS;
    if ( !c -> value )
        return iniPropertySeek( ini, c -> section, c -> key, "" ) != INI_SUCCESS ||
                iniPropertyDelete( ini ) == INI_SUCCESS;
    if ( !section && iniObjectInsert( ini, c -> section ) != INI_SUCCESS )
        return 0;
    if ( iniPropertySeek( ini, c -> section, c -> key, "" ) == INI_SUCCESS )
        return iniPropertyUpdate( ini, c -> key, c -> value ) == INI_SUCCESS;
    return iniObjectSeek( ini, c -> section ) == INI_SUCCESS &&
            iniPropertyInsert( ini, c -> key, c -> value ) == INI_SUCCESS;
}
#endif

BOOL SQLWriteFileDSN(			LPCSTR	pszFileName,
								LPCSTR	pszAppName,
								LPCSTR	pszKeyName,
								LPCSTR	pszString )
{
#ifdef ENABLE_ATOMIC_FILE_DSN
    struct file_change change;
    if ( !pszFileName || !pszAppName || ( !pszKeyName && pszString ) ||
            strlen( pszAppName ) >= INI_MAX_OBJECT_NAME ||
            ( pszKeyName && strlen( pszKeyName ) >= INI_MAX_PROPERTY_NAME ) ||
            ( pszString && strlen( pszKeyName ) + strlen( pszString ) + 2 >= INI_MAX_LINE ))
    {
        inst_logPushMsg( __FILE__, __FILE__, __LINE__, LOG_CRITICAL, ODBC_ERROR_INVALID_PATH, "" );
        return FALSE;
    }
    change.section = (char *) pszAppName;
    change.key = (char *) pszKeyName;
    change.value = (char *) pszString;
    if ( !__update_file_dsn( pszFileName, edit_file_key, &change ))
    {
        inst_logPushMsg( __FILE__, __FILE__, __LINE__, LOG_CRITICAL, ODBC_ERROR_REQUEST_FAILED, "" );
        return FALSE;
    }
    return TRUE;
#else
	HINI	hIni;
	char	szFileName[ODBC_FILENAME_MAX+7];

    if ( pszFileName == NULL ) 
    {
        inst_logPushMsg( __FILE__, __FILE__, __LINE__, LOG_CRITICAL, ODBC_ERROR_INVALID_PATH, "" );
		return FALSE;
    }
	else if ( pszFileName[0] == '/' )
	{
		strncpy( szFileName, pszFileName, sizeof(szFileName) - 5 );
	}
	else
	{	
		char szPath[ODBC_FILENAME_MAX+1];
		*szPath = '\0';
		_odbcinst_FileINI( szPath );
		snprintf( szFileName, sizeof(szFileName) - 5, "%s/%s", szPath, pszFileName );
	}

    if ( strlen( szFileName ) < 4 || strcmp( szFileName + strlen( szFileName ) - 4, ".dsn" ))
    {
        strcat( szFileName, ".dsn" );
    }

#ifdef __OS2__
	if ( iniOpen( &hIni, szFileName, "#;", '[', ']', '=', TRUE, 0L ) != INI_SUCCESS )
#else
	if ( iniOpen( &hIni, szFileName, "#;", '[', ']', '=', TRUE ) != INI_SUCCESS )
#endif
	{
       	inst_logPushMsg( __FILE__, __FILE__, __LINE__, LOG_CRITICAL, ODBC_ERROR_INVALID_PATH, "" );
		return FALSE;
	}

	/* delete section */
	if ( pszString == NULL && pszKeyName == NULL )
	{
		if ( iniObjectSeek( hIni, (char *)pszAppName ) == INI_SUCCESS )
        {
			iniObjectDelete( hIni );
        }
	}
	/* delete entry */
	else if	( pszString == NULL )
	{
		if ( iniPropertySeek( hIni, (char *)pszAppName, (char *)pszKeyName, "" ) == INI_SUCCESS )
        {
			iniPropertyDelete( hIni );
        }
	}
	else
	{
		/* add section */
		if ( iniObjectSeek( hIni, (char *)pszAppName ) != INI_SUCCESS )
        {
			iniObjectInsert( hIni, (char *)pszAppName );
        }
		/* update entry */
		if ( iniPropertySeek( hIni, (char *)pszAppName, (char *)pszKeyName, "" ) == INI_SUCCESS )
		{
			iniObjectSeek( hIni, (char *)pszAppName );
			iniPropertyUpdate( hIni, (char *)pszKeyName, (char *)pszString );
		}
		/* add entry */
		else
		{
			iniObjectSeek( hIni, (char *)pszAppName );
			iniPropertyInsert( hIni, (char *)pszKeyName, (char *)pszString );
		}
	}

	if ( iniCommit( hIni ) != INI_SUCCESS )
	{
		iniClose( hIni );
        inst_logPushMsg( __FILE__, __FILE__, __LINE__, LOG_CRITICAL, ODBC_ERROR_REQUEST_FAILED, "" );
		return FALSE;
	}

	iniClose( hIni );

	return TRUE;
#endif
}

BOOL INSTAPI SQLWriteFileDSNW(LPCWSTR  lpszFileName,
                              LPCWSTR  lpszAppName,
                              LPCWSTR  lpszKeyName,
                              LPCWSTR  lpszString)
{
	BOOL ret;
	char *file;
	char *app;
	char *key;
	char *str;

	file = lpszFileName ? _single_string_alloc_and_copy( lpszFileName ) : (char*)NULL;
	app = lpszAppName ? _single_string_alloc_and_copy( lpszAppName ) : (char*)NULL;
	key = lpszKeyName ? _single_string_alloc_and_copy( lpszKeyName ) : (char*)NULL;
	str = lpszString ? _single_string_alloc_and_copy( lpszString ) : (char*)NULL;

	ret = app ? SQLWriteFileDSN( file, app, key, str ) : FALSE;

	if ( file )
		free( file );
	if ( app )
		free( app );
	if ( key )
		free( key );
	if ( str )
		free( str );

	return ret;
}
