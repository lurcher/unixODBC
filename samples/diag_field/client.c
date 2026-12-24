#include <sql.h>
#include <sqlext.h>
#include <stdio.h>
#include <string.h>
#define OK(expr)                                                                           \
    do                                                                                     \
    {                                                                                      \
        if (!SQL_SUCCEEDED(expr))                                                          \
            return 2;                                                                      \
    } while (0)

static int check_fields(SQLHSTMT stmt, int explicit_a)
{
    SQLRETURN(SQL_API * field)(SQLSMALLINT, SQLHANDLE, SQLSMALLINT, SQLSMALLINT, SQLPOINTER,
                               SQLSMALLINT, SQLSMALLINT *) =
        explicit_a ? SQLGetDiagFieldA : SQLGetDiagField;

    SQLSMALLINT full = -1, short_len = -1, wlen = -1, rec_len = -1;
    SQLCHAR buf[4] = {0xaa, 0xaa, 0xaa, 0xaa}, rec[3] = {0}, state[6];
    SQLINTEGER native;
    SQLWCHAR wide[4] = {0};
    SQLRETURN rc, trunc;
    OK(SQLGetDiagRec(SQL_HANDLE_STMT, stmt, 1, state, &native, rec, 3, &rec_len));
    OK(SQLGetDiagFieldW(SQL_HANDLE_STMT, stmt, 1, SQL_DIAG_MESSAGE_TEXT, wide, sizeof wide,
                        &wlen));
    rc = field(SQL_HANDLE_STMT, stmt, 1, SQL_DIAG_MESSAGE_TEXT, NULL, 0, &full);
    trunc = field(SQL_HANDLE_STMT, stmt, 1, SQL_DIAG_MESSAGE_TEXT, buf, 3, &short_len);
    printf("%s length=%d short_length=%d bytes=%02x %02x %02x guard=%02x W_length=%d\n",
           explicit_a ? "SQLGetDiagFieldA" : "SQLGetDiagField", full, short_len, buf[0],
           buf[1], buf[2], buf[3], wlen);
    return !(rc == SQL_SUCCESS && full == 9 && trunc == SQL_SUCCESS_WITH_INFO &&
             short_len == 9 && !memcmp(buf, "UN", 3) && buf[3] == 0xaa && wlen == 18 &&
             wide[0] == 'U' && wide[1] == 'N' && wide[2] == 'I' && !wide[3] &&
             rec_len == 9 && !memcmp(rec, "UN", 3));
}

int main(int argc, char **argv)
{
    SQLHENV env;
    SQLHDBC dbc;
    SQLHSTMT stmt;
    int plain, ansi;
    if (argc != 2)
        return 2;
    OK(SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &env));
    OK(SQLSetEnvAttr(env, SQL_ATTR_ODBC_VERSION, (SQLPOINTER)SQL_OV_ODBC3, 0));
    OK(SQLAllocHandle(SQL_HANDLE_DBC, env, &dbc));
    OK(SQLDriverConnect(dbc, NULL, (SQLCHAR *)argv[1], SQL_NTS, NULL, 0, NULL,
                        SQL_DRIVER_NOPROMPT));
    OK(SQLAllocHandle(SQL_HANDLE_STMT, dbc, &stmt));
    if (SQLExecDirect(stmt, (SQLCHAR *)"select 1", SQL_NTS) != SQL_ERROR)
        return 2;
    plain = check_fields(stmt, 0);
    ansi = check_fields(stmt, 1);
    SQLFreeHandle(SQL_HANDLE_STMT, stmt);
    SQLDisconnect(dbc);
    SQLFreeHandle(SQL_HANDLE_DBC, dbc);
    SQLFreeHandle(SQL_HANDLE_ENV, env);
    return plain > ansi ? plain : ansi;
}
