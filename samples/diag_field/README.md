# ANSI diagnostic field conversion

The sample driver reports a single statement error with the message
`UNIT TEST` for every execution. It exports the unsuffixed, A and W
field functions and logs which one the manager calls. This sample
uses one handle per type and needs no database or configured DSN.

On Linux with unixODBC headers and development libraries installed,
run these commands from samples/diag_field. The output directory
is temporary. Use the same architecture for the driver and client.

~~~sh
work=$(mktemp -d)
cc -Wall -Werror -shared -fPIC -Wl,-Bsymbolic both.c -o "$work/both.so"
cc -Wall -Werror client.c -lodbc -o "$work/client"
"$work/client" "DRIVER={$work/both.so};"
LD_LIBRARY_PATH="$PWD/../../DriverManager/.libs" "$work/client" "DRIVER={$work/both.so};"
~~~

The first run uses the default manager. The second assumes a shared
in-tree build with libodbc.so.2 under DriverManager/.libs. Check that
the library exists first or substitute the absolute build directory.

For SQLGetDiagField and SQLGetDiagFieldA the expected output includes
`length=9 short_length=9 bytes=55 4e 00 guard=aa W_length=18` with
two-byte SQLWCHAR. Before the fix the ANSI length query returned 18
and the last output byte was 49 instead of 00. SQLGetDiagRec and the
W field provide independent controls. Exit 0 means both paths passed,
1 indicates a mismatch and 2 indicates a setup or control failure.
