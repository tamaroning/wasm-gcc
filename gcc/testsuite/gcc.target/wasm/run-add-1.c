/* Execution test: compile to WAT and run with wasmtime --invoke add 3 5.
   Expected return value: 8.  Invoke spec and expected output are in wasm.exp.  */
/* { dg-do compile } */
/* { dg-options "" } */

int
add (int a, int b)
{
  return a + b;
}
