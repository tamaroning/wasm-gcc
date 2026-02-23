/* Test that a simple add generates i32.add.  */
/* { dg-do compile } */
/* { dg-options "" } */

int
add (int a, int b)
{
  return a + b;
}

/* { dg-final { scan-assembler "i32\.add" } } */
