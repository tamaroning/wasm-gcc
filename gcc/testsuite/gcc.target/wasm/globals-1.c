/* Test that scalar globals are emitted as (global $name ...) and
   accessed via global.get / global.set.  */
/* { dg-do compile } */
/* { dg-options "" } */

int g_int = 10;
long long g_ll;
static int s_int = -1;

int
read_global (void)
{
  return g_int;
}

void
write_global (int x)
{
  g_int = x;
}

int
read_static (void)
{
  return s_int;
}

/* { dg-final { scan-assembler "\\(global \\$" } } */
/* { dg-final { scan-assembler "global\\.get \\$" } } */
/* { dg-final { scan-assembler "global\\.set \\$" } } */
