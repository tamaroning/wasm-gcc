/* Execution test: global variable read.  Compile to WAT and run
   wasmtime --invoke read_global.  Expected return: 42.  */
/* { dg-do compile } */
/* { dg-options "" } */

int global_val = 42;

int
read_global (void)
{
  return global_val;
}
