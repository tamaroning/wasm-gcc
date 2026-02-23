/* Test that basic i32 arithmetic and bitwise ops are generated.  */
/* { dg-do compile } */
/* { dg-options "" } */

int
add (int a, int b)
{
  return a + b;
}

int
sub (int a, int b)
{
  return a - b;
}

int
mul (int a, int b)
{
  return a * b;
}

int
and_op (int a, int b)
{
  return a & b;
}

int
or_op (int a, int b)
{
  return a | b;
}

int
xor_op (int a, int b)
{
  return a ^ b;
}

/* { dg-final { scan-assembler "i32\.add" } } */
/* { dg-final { scan-assembler "i32\.sub" } } */
/* { dg-final { scan-assembler "i32\.mul" } } */
/* { dg-final { scan-assembler "i32\.and" } } */
/* { dg-final { scan-assembler "i32\.or" } } */
/* { dg-final { scan-assembler "i32\.xor" } } */
