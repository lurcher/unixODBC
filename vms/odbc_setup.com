$ whoami = f$parse(f$environment("PROCEDURE"),,,,"NO_CONCEAL")
$ whereami = f$parse(whoami,,,"DEVICE") + f$parse(whoami,,,"DIRECTORY") - ".][000000]" - "][" - ".]" - "]" + "]"
$ define ODBC_LIBDIR 'whereami'
$ incdir = whereami - "]" + ".INCLUDE]"
$ define ODBC_INCDIR 'incdir'
$!
$ file_loop:
$   file = f$search("ODBC_LIBDIR:LIB*ODBC*.EXE")
$   if file .eqs. "" then goto file_loop_end
$   image_name = f$parse(file,,,"NAME")
$   define 'f$edit(image_name,"UPCASE")' "ODBC_LIBDIR:''image_name'.EXE"
$   goto file_loop
$ file_loop_end:
$!
$ isql :== $ODBC_LIBDIR:ISQL.EXE
$ iusql :== $ODBC_LIBDIR:IUSQL.EXE
$ slencheck :== $ODBC_LIBDIR:SLENCHECK.EXE
$ odbcinst :== $ODBC_LIBDIR:ODBCINST.EXE
$ exit
