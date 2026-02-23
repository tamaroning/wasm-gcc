/* Target definitions for WebAssembly.
   Copyright (C) 2025 Free Software Foundation, Inc.

   This file is part of GCC.

   GCC is free software; you can redistribute it and/or modify it
   under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 3, or (at your option)
   any later version.

   GCC is distributed in the hope that it will be useful, but WITHOUT
   ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
   or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public
   License for more details.

   You should have received a copy of the GNU General Public License
   along with GCC; see the file COPYING3.  If not see
   <http://www.gnu.org/licenses/>.  */

#ifndef GCC_WASM_H
#define GCC_WASM_H

/**** Controlling the Compilation Driver.  */

#define ASM_SPEC ""
#define LINK_SPEC ""
#define LIB_SPEC ""
#define STARTFILE_SPEC ""
#define ENDFILE_SPEC ""

/**** Run-time Target Specification.  */

#define TARGET_CPU_CPP_BUILTINS() wasm_target_macros (pfile)

/**** Storage Layout.  */

#define BITS_BIG_ENDIAN 0
#define BYTES_BIG_ENDIAN 0
#define WORDS_BIG_ENDIAN 0

#define BITS_PER_WORD 32
#define UNITS_PER_WORD 4

#define PARM_BOUNDARY 32
#define STACK_BOUNDARY 64
#define FUNCTION_BOUNDARY 32
#define BIGGEST_ALIGNMENT 64
#define FASTEST_ALIGNMENT 32
#define STRICT_ALIGNMENT 0

#define STACK_SIZE_MODE Pmode

/**** Layout of Source Language Data Types.  */

#define INT_TYPE_SIZE 32
#define SHORT_TYPE_SIZE 16
#define LONG_TYPE_SIZE 32
#define LONG_LONG_TYPE_SIZE 64
#define CHAR_TYPE_SIZE 8

#define DEFAULT_SIGNED_CHAR 1

#define SIZE_TYPE "unsigned int"
#define PTRDIFF_TYPE "int"

#define WCHAR_TYPE "int"
#define WCHAR_TYPE_SIZE 32
#define WINT_TYPE "int"
#define WINT_TYPE_SIZE 32

/* INT*_TYPE, UINT*_TYPE, SIG_ATOMIC_TYPE, INTPTR_TYPE, UINTPTR_TYPE,
   and *_LEAST*_TYPE / *_FAST*_TYPE are provided by newlib-stdint.h.  */

/**** Register Usage.  */

/* WebAssembly is a stack machine, but GCC's RTL needs registers.
   We define a set of virtual registers:
     VREG0..VREG15  - general-purpose virtual registers (i32/i64)
     FREG0..FREG15  - floating-point virtual registers (f32/f64)
     FP             - frame pointer (virtual)
     AP             - argument pointer (eliminated)
     SP             - stack pointer (eliminated)  */

#define WASM_VREG0 0
#define WASM_VREG15 15
#define WASM_FREG0 16
#define WASM_FREG15 31
#define WASM_FP 32
#define WASM_AP 33
#define WASM_SP 34

#define FIRST_PSEUDO_REGISTER 35

#define FIXED_REGISTERS                                                        \
  {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,                       \
   0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1}

#define CALL_USED_REGISTERS                                                    \
  {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,                       \
   1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1}

/**** Register Classes.
   GR_REGS includes $fp, $ap, $sp (in addition to $v0..$v15) so that the
   constraint "r" in move patterns (e.g. *movsi in wasm.md) accepts these
   fixed registers.  Without that, LRA can generate (set (reg $vN) (reg $fp))
   and constrain_operands would fail (no alternative allows $fp as "r"), leading
   to an ICE in extract_constrain_insn.  See docs/2026-02-23-wasm-register-classes-gr-regs.md
   for the full rationale.  */

enum reg_class
{
  NO_REGS,
  GR_REGS,
  FR_REGS,
  ALL_REGS,
  LIM_REG_CLASSES
};

#define N_REG_CLASSES (int) LIM_REG_CLASSES
#define GENERAL_REGS GR_REGS

#define REG_CLASS_NAMES {"NO_REGS", "GR_REGS", "FR_REGS", "ALL_REGS"}

#define REG_CLASS_CONTENTS                                                     \
  {                                                                            \
    {0x00000000, 0x00000000}, /* NO_REGS */                                    \
    {0x0000ffff, 0x00000007}, /* GR_REGS: VREG0..VREG15, $fp, $ap, $sp */      \
    {0xffff0000, 0x00000000}, /* FR_REGS: FREG0..FREG15 */                     \
    {0xffffffff, 0x00000007}, /* ALL_REGS */                                   \
  }

#define REGNO_REG_CLASS(REGNO)                                                 \
  ((REGNO) <= WASM_VREG15   ? GR_REGS                                          \
   : (REGNO) <= WASM_FREG15 ? FR_REGS                                          \
   : (REGNO) == WASM_FP || (REGNO) == WASM_AP || (REGNO) == WASM_SP ? GR_REGS  \
			    : ALL_REGS)

#define BASE_REG_CLASS GR_REGS
#define INDEX_REG_CLASS NO_REGS

#define REGNO_OK_FOR_BASE_P(REGNO)                                             \
  ((REGNO) <= WASM_VREG15 || (REGNO) == WASM_FP || (REGNO) == WASM_SP)

#define REGNO_OK_FOR_INDEX_P(REGNO) false

/**** Debugging Info.  */

#undef PREFERRED_DEBUGGING_TYPE
#define PREFERRED_DEBUGGING_TYPE DWARF2_DEBUG

#define DWARF2_DEBUGGING_INFO 1
#define DWARF2_FRAME_INFO 0

/**** Stack Layout and Calling Conventions.  */

#define STACK_GROWS_DOWNWARD 1
#define FRAME_GROWS_DOWNWARD 1

#define FIRST_PARM_OFFSET(FNDECL) 0

#define RETURN_ADDR_RTX(count, frame) const0_rtx

#define FRAME_POINTER_REGNUM WASM_FP
#define ARG_POINTER_REGNUM WASM_AP
#define STACK_POINTER_REGNUM WASM_SP

#define ELIMINABLE_REGS                                                        \
  {                                                                            \
    {ARG_POINTER_REGNUM, FRAME_POINTER_REGNUM},                                \
    {                                                                          \
      STACK_POINTER_REGNUM, FRAME_POINTER_REGNUM                               \
    }                                                                          \
  }

#define INITIAL_ELIMINATION_OFFSET(FROM, TO, OFFSET)                           \
  do                                                                           \
    {                                                                          \
      (OFFSET) = wasm_initial_elimination_offset ((FROM), (TO));               \
    }                                                                          \
  while (0)

/**** Passing Function Arguments on the Stack.  */

#define ACCUMULATE_OUTGOING_ARGS 1

/**** Passing Arguments in Registers.  */

#define CUMULATIVE_ARGS int

#define INIT_CUMULATIVE_ARGS(CUM, FNTYPE, LIBNAME, FNDECL, N_NAMED_ARGS)       \
  memset (&(CUM), 0, sizeof (CUM))

#define FUNCTION_ARG_REGNO_P(N) ((N) >= WASM_VREG0 && (N) <= WASM_VREG15)

/**** How Scalar Function Values are Returned.  */

#define LIBCALL_VALUE(MODE)                                                    \
  gen_rtx_REG ((MODE), SCALAR_FLOAT_MODE_P (MODE) ? WASM_FREG0 : WASM_VREG0)

/**** Generating Code for Profiling.  */

#define FUNCTION_PROFILER(FILE, LABELNO)                                       \
  do                                                                           \
    {                                                                          \
    }                                                                          \
  while (0)

/**** Function Entry and Exit.  */

#define EXIT_IGNORE_STACK 1

/**** Support for Nested Functions.  */

#define TRAMPOLINE_SIZE 0

/**** Addressing Modes.  */

#define MAX_REGS_PER_ADDRESS 1
#define CONSTANT_ADDRESS_P(X) 0

/**** Describing Relative Costs of Operations.  */

#define BRANCH_COST(SPEED_P, PREDICTABLE_P) 1
#define SLOW_BYTE_ACCESS 0
#define MOVE_RATIO(speed) 4
#define MOVE_MAX 4

/**** Dividing the Output into Sections.  */

/* WAT format: no .text/.data directives inside (module ...).  */
#define TEXT_SECTION_ASM_OP ""
#define DATA_SECTION_ASM_OP "\t.data"
#define BSS_SECTION_ASM_OP "\t.bss"

/**** Defining the Output Assembler Language.  */

#define ASM_COMMENT_START "#"

#ifndef ASM_APP_ON
#define ASM_APP_ON "# APP\n"
#endif

#ifndef ASM_APP_OFF
#define ASM_APP_OFF "# NO_APP\n"
#endif

#define REGISTER_NAMES                                                         \
  {"$v0",  "$v1",  "$v2",  "$v3",  "$v4",  "$v5",  "$v6",  "$v7", "$v8",       \
   "$v9",  "$v10", "$v11", "$v12", "$v13", "$v14", "$v15", "$f0", "$f1",       \
   "$f2",  "$f3",  "$f4",  "$f5",  "$f6",  "$f7",  "$f8",  "$f9", "$f10",      \
   "$f11", "$f12", "$f13", "$f14", "$f15", "$fp",  "$ap",  "$sp"}

#define LOCAL_LABEL_PREFIX "."
#define USER_LABEL_PREFIX ""

#define PRINT_OPERAND(STREAM, X, CODE)                                         \
  wasm_print_operand ((STREAM), (X), (CODE))

#define PRINT_OPERAND_ADDRESS(STREAM, X)                                       \
  wasm_print_operand_address ((STREAM), (X))

/* WAT has no .align; suppress to keep module valid.  */
#define ASM_OUTPUT_ALIGN(STREAM, LOG)                                          \
  do                                                                           \
    {                                                                          \
    }                                                                          \
  while (0)

/* WAT: no .global; symbol is already in (func $name ...).  */
#define GLOBAL_ASM_OP ""

/* WAT has no .size directive.  */
#undef ASM_DECLARE_FUNCTION_SIZE
#define ASM_DECLARE_FUNCTION_SIZE(FILE, FNAME, DECL)                           \
  do                                                                           \
    {                                                                          \
    }                                                                          \
  while (0)

#define ASM_DECLARE_FUNCTION_NAME(FILE, NAME, DECL)                            \
  wasm_declare_function_name ((FILE), (NAME), (DECL))

#undef ASM_GENERATE_INTERNAL_LABEL
#define ASM_GENERATE_INTERNAL_LABEL(LABEL, PREFIX, NUM)                        \
  sprintf ((LABEL), "*%s%s%ld", (LOCAL_LABEL_PREFIX), (PREFIX), (long) (NUM))

/**** Miscellaneous Parameters.  */

#define CASE_VECTOR_MODE SImode
#define WORD_REGISTER_OPERATIONS 1
#define LOAD_EXTEND_OP(MODE) ZERO_EXTEND

#define Pmode SImode
#define FUNCTION_MODE SImode

#define MATH_LIBRARY ""

#define NO_FUNCTION_CSE 1

#define DO_GLOBAL_CTORS_BODY                                                   \
  do                                                                           \
    {                                                                          \
    }                                                                          \
  while (0)
#define DO_GLOBAL_DTORS_BODY                                                   \
  do                                                                           \
    {                                                                          \
    }                                                                          \
  while (0)

#endif /* ! GCC_WASM_H */
