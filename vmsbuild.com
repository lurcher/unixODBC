$! vmsbuild.com -- DCL procedure to build unixODBC on OpenVMS
$!
$ say := "write sys$OUTPUT"
$ whoami = f$parse(f$environment("PROCEDURE"),,,,"NO_CONCEAL")
$ cwd = f$parse(whoami,,,"DEVICE") + f$parse(whoami,,,"DIRECTORY") - ".][000000]" - "][" - ".]" - "]" + "]"
$ set default 'cwd'
$! 
$ basedir = cwd - "]"
$ define/translation=concealed ODBCSRC "''basedir'.]"
$!
$! Optional readline support for isql and iusql: define READLINE_INCDIR as the
$! directory containing readline.h, and READLINE_LIBDIR as the directory
$! containing LIBREADLINE32.OLB.
$ readline_link = ""
$ if f$trnlnm("READLINE_INCDIR") .nes. "" .and. f$trnlnm("READLINE_LIBDIR") .nes. "" -
	then readline_link = ",READLINE_LIBDIR:LIBREADLINE32.OLB/library"
$!
$ if p1 .eqs. "" then $goto ERR_NOPARAMS
$!
$ includes = "ODBCSRC:[000000],ODBCSRC:[include],ODBCSRC:[extras],ODBCSRC:[vms]"
$! For now, hide warnings about signed/unsigned char mismatch - occurs frequently
$! in this codebase when using SQLCHAR with string functions.
$ CFLAGS="/names=(as_is,shortened)/prefix=all/include=(" + includes + ")" -
	+ "/define=HAVE_CONFIG_H=1" -
	+ "/warnings=(DISABLE=PTRMISMATCH,DISABLE=PTRMISMATCH1)"
$ LFLAGS="/nodebug/notrace"
$!
$ if p2 .eqs. "DEBUG"
$ then
$     CFLAGS = CFLAGS + "/noopt/debug"
$     LFLAGS = LFLAGS + "/debug/trace"
$ endif
$!
$ if p1 .eqs. "CLEAN" 
$ then
$   set default 'cwd'
$   d = f$parse(whoami,,,"DEVICE") + f$parse(whoami,,,"DIRECTORY") - ".][000000]" - "][" - ".]" - "]" + "]"
$   say "Removing all object files and listings"
$   if f$search("[...]*.obj;*") .nes. "" then delete/noconfirm [...]*.obj;*
$   if f$search("[...]*.lis;*") .nes. "" then delete/noconfirm [...]*.lis;*
$   say "Removing all object libraries and linker maps"
$   if f$search("[...]*.olb;*") .nes. "" then delete/noconfirm [...]*.olb;*
$   if f$search("[...]*.map;*") .nes. "" then delete/noconfirm [...]*.map;*
$   goto all_done
$ endif
$!
$ if p1 .eqs. "COMPILE" .or. p1 .eqs. "ALL"
$ then
$   say "Compiling unixODBC"
$   if f$search("ODBCSRC:[vms]libodbcinst.olb") .eqs. "" then library/create ODBCSRC:[vms]libodbcinst.olb
$   if f$search("ODBCSRC:[vms]libodbc.olb") .eqs. "" then library/create ODBCSRC:[vms]libodbc.olb
$   if f$search("ODBCSRC:[vms]libodbcpsql.olb") .eqs. "" then library/create ODBCSRC:[vms]libodbcpsql.olb
$   call create_vmsconfig_h
$   call compile "ODBCSRC:[extras]" "*.c" "ODBCSRC:[vms]libodbcinst.olb" "ODBCSRC:[vms]libodbc.olb"
$   call compile "ODBCSRC:[ini]" "*.c" "ODBCSRC:[vms]libodbcinst.olb" "ODBCSRC:[vms]libodbc.olb"
$   call compile "ODBCSRC:[log]" "*.c" "ODBCSRC:[vms]libodbcinst.olb"
$   call compile "ODBCSRC:[lst]" "*.c" "ODBCSRC:[vms]libodbcinst.olb" "ODBCSRC:[vms]libodbc.olb"
$   call compile "ODBCSRC:[odbcinst]" "*.c" "ODBCSRC:[vms]libodbcinst.olb"
$   call compile "ODBCSRC:[drivermanager]" "*.c" "ODBCSRC:[vms]libodbc.olb"
$   if readline_link .nes. "" then say "Building isql and iusql with readline"
$!  lets #include <readline/readline.h> find READLINE_INCDIR
$   if readline_link .nes. "" then define/process readline READLINE_INCDIR:
$   call compile "ODBCSRC:[exe]" "*.c"
$   if readline_link .nes. "" then deassign/process readline
$   if f$getdvi("ODBCSRC:", "ACPTYPE") .eqs. "F11V5"
$   then
$       set process/parse=extended
$       call compile "ODBCSRC:[Drivers.Postgre7^.1]" "*.c" "ODBCSRC:[vms]libodbcpsql.olb"
$   else
$       call compile "ODBCSRC:[Drivers.Postgre7_1]" "*.c" "ODBCSRC:[vms]libodbcpsql.olb"
$   endif
$   set default 'cwd'
$!
$ endif
$!
$ if f$trnlnm("ODBC_LIBDIR").eqs.""
$ then
$     if f$search("ODBCSRC:[000000]odbclib.dir") .eqs. ""
$     then
$       create/directory/log ODBCSRC:[odbclib]
$     endif
$     libdir = f$parse("ODBCSRC:[odbclib]",,,,"NO_CONCEAL")  -".][000000"-"]["-"].;"+"]"
$     define/process ODBC_LIBDIR 'libdir'
$     say "Defining ODBC_LIBDIR as """ + f$trnlnm("ODBC_LIBDIR") + """
$ else
$     if f$search("ODBC_LIBDIR") .eqs. ""
$     then
$       create/directory/log ODBC_LIBDIR
$     endif
$ endif
$!
$! Build Shared objects
$!
$ if p1 .eqs. "LINK" .or. p1 .eqs. "ALL"
$ then
$   set default ODBCSRC:[vms]
$!
$   say "Linking libodbcinst.exe"
$   link 'LFLAGS' libodbcinst.olb/library,odbcinst_axp.opt/opt,gsmatch.opt/opt/share=libodbcinst.exe
$!
$   say "Linking libodbc.exe"
$   link 'LFLAGS' libodbc.olb/library,odbc_axp.opt/opt,gsmatch.opt/opt/share=libodbc.exe
$!
$!  The following kludge brought to you by the fact that on ODS-5 disks the C compiler 
$!  may create module names in upper or mixed case depending on how the archive was 
$!  unpacked.  Try lower case and if it's not there, assume uppper case.
$!
$   module = "psqlodbc"
$   module_exists == 0
$   call check_module "''module'" "libodbcpsql.olb"
$   if .not. module_exists then module = f$edit(module,"UPCASE")
$!
$   say "Linking libodbcpsql.exe"
$   link 'LFLAGS' libodbcpsql.olb/library/include="''module'",odbc2_axp.opt/opt,gsmatch.opt/opt/share=libodbcpsql.exe
$!
$   set default ODBCSRC:[exe]
$   say "Linking isql.exe"
$   link 'LFLAGS' isql.OBJ'readline_link',SYS$INPUT/OPT
ODBCSRC:[vms]libodbc.exe/SHARE
$!
$   say "Linking iusql.exe"
$   link 'LFLAGS' iusql.OBJ,ODBCSRC:[vms]libodbcinst.olb/library'readline_link',SYS$INPUT/OPT
ODBCSRC:[vms]libodbc.exe/SHARE
$!
$   say "Linking slencheck.exe"
$   link 'LFLAGS' slencheck.OBJ,SYS$INPUT/OPT
ODBCSRC:[vms]libodbc.exe/SHARE
$!
$   say "Linking dltest.exe"
$   link 'LFLAGS' dltest.OBJ,ODBCSRC:[vms]libodbcinst.olb/library
$   say "Linking odbc_config.exe"
$   link 'LFLAGS' /exe=odbc_config.exe odbc-config.OBJ
$   say "Linking odbcinst.exe"
$   link 'LFLAGS' odbcinst.OBJ,ODBCSRC:[vms]libodbcinst.olb/library
$ endif
$!
$ if p1 .eqs. "INSTALL" .or. p1 .eqs. "ALL"
$ then
$!
$   copy/log ODBCSRC:[vms]libodbc*.exe ODBC_LIBDIR:
$   copy/log ODBCSRC:[vms]libodbc*.olb ODBC_LIBDIR:
$   copy/log ODBCSRC:[vms]odbc_setup.com ODBC_LIBDIR:
$   copy/log ODBCSRC:[exe]isql.exe ODBC_LIBDIR:
$   copy/log ODBCSRC:[exe]iusql.exe ODBC_LIBDIR:
$   copy/log ODBCSRC:[exe]slencheck.exe ODBC_LIBDIR:
$   copy/log ODBCSRC:[exe]dltest.exe ODBC_LIBDIR:
$   copy/log ODBCSRC:[exe]odbc_config.exe ODBC_LIBDIR:
$   copy/log ODBCSRC:[exe]odbcinst.exe ODBC_LIBDIR:
$!
$! Public headers, as installed by "make install" on other platforms
$   incdir = f$trnlnm("ODBC_LIBDIR") - "]" + ".INCLUDE]"
$   create/directory 'incdir'
$   copy/log ODBCSRC:[include]sql.h,sqlext.h,sqltypes.h,sqlucode.h,sqlspi.h,-
	odbcinst.h,odbcinstext.h,autotest.h,uodbc_stats.h,uodbc_extras.h 'incdir'
$   copy/log ODBCSRC:[000000]unixodbc.h 'incdir'
$!
$! check for odbc.ini and odbcinst.ini in ODBC_LIBDIR
$! 
$   file = f$search ("ODBC_LIBDIR:odbc.ini")
$   if file .eqs. ""
$   then 
$     say "Creating ODBC_LIBDIR:odbc.ini"
$     create ODBC_LIBDIR:odbc.ini

$   endif
$!
$   file = f$search ("ODBC_LIBDIR:odbcinst.ini")
$   if file .eqs. ""
$   then 
$     say "Creating ODBC_LIBDIR:odbcinst.ini"
$     create ODBC_LIBDIR:odbcinst.ini

$   endif
$!
$   set file ODBC_LIBDIR:*.*/protection=(w:re)
$ endif
$!
$ all_done:
$ set default 'cwd'
$ exit (1)
$!
$ ERR_NOPARAMS:
$ say " "
$ say "The correct calling sequence is: "
$ say " "
$ say "$ @vmsbuild p1 [p2]"
$ say " "
$ say "Where p1 is : "
$ say " "
$ say "    ALL      : COMPILE LINK, and INSTALL steps."
$ say "    CLEAN    : Remove all objects and object libraries."
$ say "    COMPILE  : Compile all source and produce object libraries"
$ say "    LINK     : Create shareable images"
$ say "    INSTALL  : Copy shareable images to ODBC_LIBDIR:"
$ say " "
$ say "and DEBUG may optionally be specified for p2 when p1 is COMPILE, LINK, or ALL"
$ say " "
$ if readline_link .eqs. ""
$ then
$   say "To build isql and iusql with readline line editing, first define"
$   say "    READLINE_INCDIR : directory containing readline.h"
$   say "    READLINE_LIBDIR : directory containing LIBREADLINE32.OLB"
$   say " "
$ endif
$ exit 44
$!
$! compile subroutine will compile all p2 source files
$! and place the resulting object files in libraries
$! specified as p3 and/or p4
$!
$ compile : subroutine
$ say "Compiling in ''p1'"
$ set default 'p1'
$ loop:
$   file = f$search ("''p2'",1)
$   if file .eqs. "" then goto complete
$   filename = f$parse (file,,,"name")
$   if f$edit(filename,"UPCASE") .eqs. "INIOS2PROFILE" then goto loop
$   object = F$SEARCH ("''filename'.OBJ;*",2)
$   if object .eqs. ""
$   then
$      say "cc" + CFLAGS + " ''filename'.c"
$      on warning then continue
$      on error then exit 44
$      cc 'CFLAGS' 'file'
$!     keep module names upper case to avoid insanity on ODS-5 volumes
$      if p3 .nes. "" then library/replace/log 'p3' 'f$edit(filename,"UPCASE")'
$      if p4 .nes. "" then library/replace/log 'p4' 'f$edit(filename,"UPCASE")'
$   endif
$   goto loop
$ complete:
$ set default 'cwd'
$ exit
$ endsubroutine ! compile
$
$!
$ create_vmsconfig_h : subroutine
$!
$! read version from configure.ac
$!
$ versionstring = ""
$ ver_anchor = "AC_INIT([unixODBC], ["
$ OPEN/READ/ERROR=ENDVERLOOP CFG configure.ac
$VERLOOP:
$   READ/END=ENDVERLOOP CFG line
$   IF F$EXTRACT(0, F$LENGTH(ver_anchor), line) .NES. ver_anchor THEN GOTO VERLOOP
$ ver = F$EXTRACT(F$LENGTH(ver_anchor), 255, line)
$ versionstring = F$EXTRACT(0, F$LOCATE("]", ver), ver)
$ENDVERLOOP:
$ CLOSE CFG
$ if versionstring .eqs. ""
$ then
$   WRITE SYS$ERROR """''ver_anchor'"" not found in configure.ac"
$   EXIT 44
$ endif
$ write sys$output "Version ''versionstring'"
$!
$ if f$search("ODBCSRC:[000000]config.h") .nes. "" then delete/noconfirm/nolog ODBCSRC:[000000]config.h;*
$ open/write vmsconfig ODBCSRC:[000000]config.h
$ write vmsconfig "/* auto-generated by vmsbuild.com; static settings are in [vms]config_vms.h */"
$ write vmsconfig "#define VERSION ""''versionstring'"""
$ write vmsconfig "#include ""config_vms.h"""
$ if readline_link .nes. "" then write vmsconfig "#define HAVE_READLINE 1"
$ close vmsconfig
$!
$! Paths from older versions of UnixODBC - Ensure not hanging around.
$ if f$search("ODBCSRC:[include]unixodbc.h") .nes. "" then delete/noconfirm/nolog ODBCSRC:[include]unixodbc.h;*
$ if f$search("ODBCSRC:[include]unixodbc_conf.h") .nes. "" then delete/noconfirm/nolog ODBCSRC:[include]unixodbc_conf.h;*
$! Match what goes into the Linux unixodbc.h.
$! Currently we don't bother to generate unixodbc_conf.h for VMS, nobody uses it
$ open/write unixodbcconfig ODBCSRC:[000000]unixodbc.h
$ write unixodbcconfig "/* auto-generated definitions for VMS port */"
$ write unixodbcconfig "#define HAVE_LONG_LONG 1"
$ write unixodbcconfig "#define HAVE_PWD_H 1"
$ write unixodbcconfig "#define HAVE_SYS_TYPES_H 1"
$ write unixodbcconfig "#define HAVE_UNISTD_H 1"
$ write unixodbcconfig "/* long is 4 bytes in VSI C, but 8 bytes in VSI Clang and VSI C++. */"
$ write unixodbcconfig "#ifndef SIZEOF_LONG_INT"
$ write unixodbcconfig "#define SIZEOF_LONG_INT 4"
$ write unixodbcconfig "#endif"
$ close unixodbcconfig
$ exit
$ endsubroutine ! create_vmsconfig_h
$!
$ check_module : subroutine
$!  Check for presence of a particular module in an object library.
$!  p1: module name, p2: object library
$ set noon
$ define/user_mode sys$output nl:
$ define/user_mode sys$error nl:
$ library/list/only="''p1'" 'p2'
$ if .not. $status 
$ then
$!    probably LBR$_KEYNOTFND; defer other errors until link time
$     module_exists == 0
$ else
$     module_exists == 1
$ endif
$ set on
$ exit
$ endsubroutine ! check_module
