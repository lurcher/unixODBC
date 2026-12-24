/* Single-connection diagnostic sample. No database or DSN required. */
#include <sql.h>
#include <sqlext.h>
#include <string.h>
#include <stdio.h>

static int handles[4];
static SQLRETURN copy_text(SQLWCHAR *out, SQLSMALLINT n, SQLSMALLINT *length,
                           const char *value)
{
    size_t len = strlen(value), i = 0;
    if (length)
        *length = (SQLSMALLINT)len;
    if (n < 0)
        return SQL_ERROR;
    if (!out)
        return SQL_SUCCESS;
    while (i < len && i + 1 < (size_t)n)
    {
        out[i] = value[i];
        i++;
    }
    if (n > 0)
        out[i] = 0;
    return i == len ? SQL_SUCCESS : SQL_SUCCESS_WITH_INFO;
}
SQLRETURN SQL_API SQLAllocHandle(SQLSMALLINT type, SQLHANDLE parent, SQLHANDLE *out)
{
    if (type < 1 || type > 3 || !out)
        return SQL_ERROR;
    *out = &handles[type];
    return SQL_SUCCESS;
}
SQLRETURN SQL_API SQLFreeHandle(SQLSMALLINT type, SQLHANDLE handle) { return SQL_SUCCESS; }
SQLRETURN SQL_API SQLSetEnvAttr(SQLHENV env, SQLINTEGER id, SQLPOINTER value,
                                SQLINTEGER len)
{
    return SQL_SUCCESS;
}
SQLRETURN SQL_API SQLDriverConnectW(SQLHDBC dbc, SQLHWND win, SQLWCHAR *in, SQLSMALLINT nin,
                                    SQLWCHAR *out, SQLSMALLINT n, SQLSMALLINT *len,
                                    SQLUSMALLINT flag)
{
    return copy_text(out, n, len, "");
}
SQLRETURN SQL_API SQLConnectW(SQLHDBC d, SQLWCHAR *s, SQLSMALLINT n, SQLWCHAR *u,
                              SQLSMALLINT m, SQLWCHAR *p, SQLSMALLINT k)
{
    return SQL_SUCCESS;
}
SQLRETURN SQL_API SQLGetInfoW(SQLHDBC d, SQLUSMALLINT id, SQLPOINTER p, SQLSMALLINT n,
                              SQLSMALLINT *len)
{
    SQLSMALLINT k = 0;
    if (id != SQL_DRIVER_ODBC_VER)
        return SQL_ERROR;
    SQLRETURN rc = copy_text(p, n / (SQLSMALLINT)sizeof(SQLWCHAR), &k, "03.80");
    if (len)
        *len = k * (SQLSMALLINT)sizeof(SQLWCHAR);
    return rc;
}
SQLRETURN SQL_API SQLGetFunctions(SQLHDBC d, SQLUSMALLINT id, SQLUSMALLINT *sup)
{
    unsigned short fn[] = {
        SQL_API_SQLALLOCHANDLE,   SQL_API_SQLFREEHANDLE, SQL_API_SQLSETENVATTR,
        SQL_API_SQLDRIVERCONNECT, SQL_API_SQLCONNECT,    SQL_API_SQLGETINFO,
        SQL_API_SQLGETFUNCTIONS,  SQL_API_SQLDISCONNECT, SQL_API_SQLEXECDIRECT,
        SQL_API_SQLGETDIAGFIELD,  SQL_API_SQLGETDIAGREC};
    size_t i;
    if (id == SQL_API_ODBC3_ALL_FUNCTIONS)
        memset(sup, 0, SQL_API_ODBC3_ALL_FUNCTIONS_SIZE * sizeof(*sup));
    else if (id == SQL_API_ALL_FUNCTIONS)
        memset(sup, 0, 100 * sizeof(*sup));
    else
        *sup = 0;
    for (i = 0; i < sizeof fn / sizeof *fn; i++)
    {
        if (id == SQL_API_ODBC3_ALL_FUNCTIONS)
            sup[fn[i] >> 4] |= 1U << (fn[i] & 15);
        else if (id == SQL_API_ALL_FUNCTIONS)
        {
            if (fn[i] < 100)
                sup[fn[i]] = 1;
        }
        else if (id == fn[i])
            *sup = 1;
    }
    return SQL_SUCCESS;
}
SQLRETURN SQL_API SQLDisconnect(SQLHDBC d) { return SQL_SUCCESS; }
SQLRETURN SQL_API SQLExecDirectW(SQLHSTMT s, SQLWCHAR *sql, SQLINTEGER n)
{
    return SQL_ERROR;
}
SQLRETURN SQL_API SQLGetDiagRecW(SQLSMALLINT type, SQLHANDLE h, SQLSMALLINT idx,
                                 SQLWCHAR *state, SQLINTEGER *code, SQLWCHAR *text,
                                 SQLSMALLINT n, SQLSMALLINT *len)
{
    if (type != SQL_HANDLE_STMT || idx != 1)
        return SQL_NO_DATA;
    if (state)
        copy_text(state, 6, NULL, "23000");
    if (code)
        *code = 19;
    return copy_text(text, n, len, "UNIT TEST");
}
SQLRETURN SQL_API SQLGetDiagFieldW(SQLSMALLINT type, SQLHANDLE h, SQLSMALLINT idx,
                                   SQLSMALLINT field, SQLPOINTER p, SQLSMALLINT n,
                                   SQLSMALLINT *len)
{
    SQLSMALLINT k = 0;
    if (type != SQL_HANDLE_STMT)
        return SQL_NO_DATA;
    if (field == SQL_DIAG_NUMBER)
    {
        if (p)
            *(SQLINTEGER *)p = 1;
        return SQL_SUCCESS;
    }
    if (idx != 1)
        return SQL_NO_DATA;
    if (field != SQL_DIAG_MESSAGE_TEXT)
        return SQL_ERROR;
    SQLRETURN rc = copy_text(p, n / (SQLSMALLINT)sizeof(SQLWCHAR), &k, "UNIT TEST");
    if (len)
        *len = k * (SQLSMALLINT)sizeof(SQLWCHAR);
    fprintf(stderr, "driver W field n=%d len=%d rc=%d null=%d\n", n,
            k * (SQLSMALLINT)sizeof(SQLWCHAR), rc, p == NULL);
    return rc;
}

SQLRETURN SQL_API SQLGetDiagField(SQLSMALLINT type, SQLHANDLE h, SQLSMALLINT idx,
                                  SQLSMALLINT field, SQLPOINTER p, SQLSMALLINT n,
                                  SQLSMALLINT *len)
{
    static const char text[] = "UNIT TEST";
    fprintf(stderr, "driver ANSI field n=%d\n", n);
    if (type != SQL_HANDLE_STMT || idx != 1)
        return SQL_NO_DATA;
    if (field != SQL_DIAG_MESSAGE_TEXT || n < 0)
        return SQL_ERROR;
    if (len)
        *len = 9;
    if (!p)
        return SQL_SUCCESS;
    if (n > 0)
    {
        int bytes = n > 9 ? 9 : n - 1;
        memcpy(p, text, bytes);
        ((char *)p)[bytes] = 0;
    }
    return n > 9 ? SQL_SUCCESS : SQL_SUCCESS_WITH_INFO;
}
SQLRETURN SQL_API SQLGetDiagFieldA(SQLSMALLINT type, SQLHANDLE h, SQLSMALLINT idx,
                                   SQLSMALLINT field, SQLPOINTER p, SQLSMALLINT n,
                                   SQLSMALLINT *len)
{
    fprintf(stderr, "driver explicit A field n=%d\n", n);
    return SQLGetDiagField(type, h, idx, field, p, n, len);
}
