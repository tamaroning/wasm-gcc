/* Prototypes for WebAssembly target functions.
   Copyright (C) 2025 Free Software Foundation, Inc.

   This file is part of GCC.

   GCC is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 3, or (at your option)
   any later version.

   GCC is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with GCC; see the file COPYING3.  If not see
   <http://www.gnu.org/licenses/>.  */

#ifndef GCC_WASM_PROTOS_H
#define GCC_WASM_PROTOS_H

extern HOST_WIDE_INT wasm_initial_elimination_offset (int, int);
extern void wasm_target_macros (cpp_reader *);
extern void wasm_print_operand (FILE *, rtx, int);
extern void wasm_print_operand_address (FILE *, rtx);
extern void wasm_expand_prologue (void);
extern void wasm_expand_epilogue (void);
extern void wasm_declare_function_name (FILE *, const char *, tree);

#endif /* ! GCC_WASM_PROTOS_H */
