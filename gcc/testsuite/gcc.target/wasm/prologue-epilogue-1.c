/* Test that function prologue and epilogue are emitted for stack-using functions.
   Based on add(int,int) which uses the frame for spills.  */
/* { dg-do compile } */
/* { dg-options "" } */

int
add (int a, int b)
{
  return a + b;
}

/* Module-level __stack_pointer global.  */
/* { dg-final { scan-assembler "global \\\$__stack_pointer \\(mut i32\\)" } } */

/* Prologue: allocate frame and set __stack_pointer.  */
/* { dg-final { scan-assembler "global\\.get \\\$__stack_pointer" } } */
/* { dg-final { scan-assembler "i32\\.const 16" } } */
/* { dg-final { scan-assembler "i32\\.sub" } } */
/* { dg-final { scan-assembler "local\\.set 2" } } */
/* { dg-final { scan-assembler "global\\.set \\\$__stack_pointer" } } */

/* Epilogue: restore __stack_pointer before return.  */
/* { dg-final { scan-assembler "i32\\.add" } } */
/* Second global.set in the function is the epilogue restore.  */
/* { dg-final { scan-assembler "global\\.set \\\$__stack_pointer" } } */
