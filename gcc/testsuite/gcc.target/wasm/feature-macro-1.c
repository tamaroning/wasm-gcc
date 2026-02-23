/* Test that __wasm__ and __wasm32__ are defined.  */
/* { dg-do compile } */
/* { dg-options "" } */

#ifndef __wasm__
#error __wasm__ undefined
#endif

#ifndef __wasm32__
#error __wasm32__ undefined
#endif

int
foo (void)
{
  return 0;
}
