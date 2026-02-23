/* Subroutines used for code generation for WebAssembly.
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

#define IN_TARGET_CODE 1

#include "config.h"
#include "system.h"
#include "coretypes.h"
#include "tm.h"
#include "rtl.h"
#include "regs.h"
#include "insn-config.h"
#include "insn-attr.h"
#include "recog.h"
#include "output.h"
#include "tree.h"
#include "stringpool.h"
#include "attribs.h"
#include "varasm.h"
#include "stor-layout.h"
#include "real.h"
#include "calls.h"
#include "function.h"
#include "poly-int.h"
#include "explow.h"
#include "memmodel.h"
#include "emit-rtl.h"
#include "reload.h"
#include "tm_p.h"
#include "target.h"
#include "target-def.h"
#include "basic-block.h"
#include "expr.h"
#include "optabs.h"
#include "bitmap.h"
#include "df.h"
#include "diagnostic.h"
#include "builtins.h"
#include "predict.h"
#include "langhooks.h"
#include "version.h"

/* Per-function machine data.  */
struct GTY (()) machine_function
{
  int local_vars_size;
};

/* WebAssembly stack: linear memory stack managed via global __stack_pointer.
   Prologue subtracts frame size and stores the new sp in a local (frame pointer).
   Epilogue adds frame size back and sets __stack_pointer.  */

#define WASM_STACK_ALIGN 16
/* TODO: Make configurable (e.g. -mstack-size) or derive from linear memory.  */
#define WASM_STACK_POINTER_INIT 0x10000
#define WASM_STACK_POINTER_NAME "__stack_pointer"
#define WASM_INITIAL_MEMORY_PAGES 2

/* Compute the offset between two eliminable registers.  */

HOST_WIDE_INT
wasm_initial_elimination_offset (int from, int to)
{
  if (from == ARG_POINTER_REGNUM && to == FRAME_POINTER_REGNUM)
    return 0;
  if (from == STACK_POINTER_REGNUM && to == FRAME_POINTER_REGNUM)
    /* TODO: Polynomial frame size may need different handling.  */
    return constant_lower_bound (get_frame_size ());

  gcc_unreachable ();
}

/* Return the number of parameters of function type FNTYPE.  */

static int
wasm_num_params (tree fntype)
{
  tree arg_types = TYPE_ARG_TYPES (fntype);
  int n = 0;
  for (tree a = arg_types; a && TREE_VALUE (a) != void_type_node;
       a = TREE_CHAIN (a))
    n++;
  return n;
}

/* Return the frame size to use in prologue/epilogue (aligned, at least 16).  */

static HOST_WIDE_INT
wasm_frame_size (void)
{
  HOST_WIDE_INT raw = constant_lower_bound (get_frame_size ());
  if (raw <= 0)
    return 0;
  HOST_WIDE_INT size = (raw + WASM_STACK_ALIGN - 1) & ~(WASM_STACK_ALIGN - 1);
  return size < WASM_STACK_ALIGN ? WASM_STACK_ALIGN : size;
}

/* Return the WAT local index for the frame pointer.  Locals are declared
   in order: optional return-value slot (when nparams==0 and returns non-void),
   then optional frame pointer (i32).  So FP is at nparams + (return slot).  */

static int
wasm_fp_local_index (tree fntype)
{
  int n = wasm_num_params (fntype);
  tree ret = TREE_TYPE (fntype);
  bool ret_slot = (ret && TREE_CODE (ret) != VOID_TYPE && n == 0);
  return n + (ret_slot ? 1 : 0);
}

/* Forward declaration for wasm_emit_global.  */
static const char *wasm_type_string (tree type);

/* Section for scalar globals emitted as (global $name ...).  */
static section *wasm_global_section;

/* Callback for wasm_global_section: emit (global $name (mut type) (init)).  */

static bool
wasm_emit_global (tree decl, const char *name,
		  unsigned HOST_WIDE_INT size ATTRIBUTE_UNUSED,
		  unsigned HOST_WIDE_INT rounded ATTRIBUTE_UNUSED)
{
  tree type = TREE_TYPE (decl);
  machine_mode mode = TYPE_MODE (type);
  const char *wat_type = wasm_type_string (type);
  if (!wat_type)
    return false;

  tree init = DECL_INITIAL (decl);
  bool mut = true;

  fprintf (asm_out_file, "  (global $%s (mut %s) ", name, wat_type);
  if (init && TREE_CODE (init) == INTEGER_CST)
    {
      if (mode == E_SImode)
	fprintf (asm_out_file, "(i32.const " HOST_WIDE_INT_PRINT_DEC "))\n",
		 tree_to_shwi (init));
      else if (mode == E_DImode)
	fprintf (asm_out_file, "(i64.const " HOST_WIDE_INT_PRINT_DEC "))\n",
		 tree_to_shwi (init));
      else
	return false;
    }
  else if (init && TREE_CODE (init) == REAL_CST)
    {
      /* REAL_CST は TREE_REAL_CST_PTR から直接取り出す.  */
      const REAL_VALUE_TYPE *rp = TREE_REAL_CST_PTR (init);
      REAL_VALUE_TYPE r = *rp;
      char buf[64];
      if (mode == E_SFmode)
	{
	  real_to_decimal (buf, &r, sizeof (buf), 0, 1);
	  fprintf (asm_out_file, "(f32.const %s))\n", buf);
	}
      else if (mode == E_DFmode)
	{
	  real_to_decimal (buf, &r, sizeof (buf), 0, 1);
	  fprintf (asm_out_file, "(f64.const %s))\n", buf);
	}
      else
	return false;
    }
  else
    {
      if (mode == E_SImode)
	fprintf (asm_out_file, "(i32.const 0))\n");
      else if (mode == E_DImode)
	fprintf (asm_out_file, "(i64.const 0))\n");
      else if (mode == E_SFmode)
	fprintf (asm_out_file, "(f32.const 0))\n");
      else if (mode == E_DFmode)
	fprintf (asm_out_file, "(f64.const 0))\n");
      else
	return false;
    }
  return true;
}

/* Return true if DECL is a simple scalar global we can emit as (global ...).  */

static bool
wasm_global_scalar_p (tree decl)
{
  if (!VAR_P (decl) || DECL_IN_CONSTANT_POOL (decl))
    return false;
  tree type = TREE_TYPE (decl);
  if (TREE_CODE (type) == ARRAY_TYPE || AGGREGATE_TYPE_P (type))
    return false;
  unsigned HOST_WIDE_INT size = tree_to_uhwi (DECL_SIZE_UNIT (decl));
  if (size != 4 && size != 8)
    return false;
  machine_mode mode = TYPE_MODE (type);
  if (mode != E_SImode && mode != E_DImode
      && mode != E_SFmode && mode != E_DFmode)
    return false;
  return true;
}

/* Implement TARGET_ASM_SELECT_SECTION.  Put scalar globals in wasm_global_section
   so they are emitted as (global $name ...) instead of linear memory.  */

static section *
wasm_select_section (tree decl, int reloc ATTRIBUTE_UNUSED,
		     unsigned HOST_WIDE_INT align ATTRIBUTE_UNUSED)
{
  if (wasm_global_scalar_p (decl))
    {
      if (!wasm_global_section)
	wasm_global_section = get_noswitch_section (SECTION_WRITE, wasm_emit_global);
      return wasm_global_section;
    }
  return default_select_section (decl, reloc, align);
}

/* Implement TARGET_OPTION_OVERRIDE.  */

static void
wasm_option_override (void)
{}

/* Implement TARGET_COMPUTE_FRAME_LAYOUT.  */

static void
wasm_compute_frame_layout (void)
{
  /* TODO: Consider setting or aligning frame size when frame_pointer_needed
     so that get_frame_size () is non-zero whenever we need a frame.  */
}

/* Emit function prologue.  */

void
wasm_expand_prologue (void)
{
  /* FIXME: Prologue is emitted only from TARGET_ASM_FUNCTION_PROLOGUE.
     Ensure this no-op is correct for passes that expect prologue RTL
     (e.g. shrink-wrapping, stack clash).  */
}

/* Emit function epilogue.  */

void
wasm_expand_epilogue (void)
{
  /* FIXME: Epilogue is emitted only from TARGET_ASM_FUNCTION_EPILOGUE.
     Ensure this no-op is correct for passes that expect epilogue RTL.  */
}

/* Return the WAT type string for a tree type (param/result).  */

static const char *
wasm_type_string (tree type)
{
  if (type == void_type_node)
    return NULL;
  machine_mode mode = TYPE_MODE (type);
  switch (mode)
    {
    case E_SImode:
      return "i32";
    case E_DImode:
      return "i64";
    case E_SFmode:
      return "f32";
    case E_DFmode:
      return "f64";
    default:
      return "i32";
    }
}

/* Output WAT (func $name (param ...) (result ...) for the current function.  */

void
wasm_declare_function_name (FILE *file, const char *name, tree decl)
{
  tree fntype = TREE_TYPE (decl);
  tree ret_type = TREE_TYPE (fntype);
  tree arg_types = TYPE_ARG_TYPES (fntype);
  const char *ret_str = wasm_type_string (ret_type);

  /* Export so that wasmtime --invoke can call the function by name.  */
  // TODO: export should be configurable
  fprintf (file, "(func $%s (export \"%s\")", name, name);
  for (tree a = arg_types; a && TREE_VALUE (a) != void_type_node;
       a = TREE_CHAIN (a))
    {
      const char *p = wasm_type_string (TREE_VALUE (a));
      if (p)
	fprintf (file, " (param %s)", p);
    }
  if (ret_str)
    fprintf (file, " (result %s)", ret_str);
  /* Locals: return-value slot (when nparams==0 so VREG0/FREG0 use local 0),
     then frame pointer (i32) when frame is used.  */
  {
    int nparams = wasm_num_params (fntype);
    if (ret_str && nparams == 0)
      fprintf (file, " (local %s)", ret_str);
    if (wasm_frame_size () > 0)
      fprintf (file, " (local i32)");
  }
  fprintf (file, "\n  ");
}

/* Emit WAT @producers and @custom "target_features" sections.
   See wasm.md for the format.  */

static void
wasm_emit_producers_and_features (void)
{
  const char *lang = lang_hooks.name ? lang_hooks.name : "C";
  fprintf (asm_out_file, "  (@producers\n");
  fprintf (asm_out_file, "    (language \"%s\" \"\")\n", lang);
  fprintf (asm_out_file, "    (processed-by \"GCC\" \"%s\")\n",
	   version_string);
  fprintf (asm_out_file, "  )\n");

  /* target_features payload: 0x2B (+) or 0x2D (-) then UTF-8 name per feature.
     Emit as WAT $hex.  */
  static const struct
  {
    bool enabled;
    const char *name;
  } features[] = {
    { TARGET_BULK_MEMORY, "bulk-memory" },
    { TARGET_MULTIVALUE, "multivalue" },
    { TARGET_MUTABLE_GLOBALS, "mutable-globals" },
    { TARGET_SIGN_EXT, "sign-ext" },
    { TARGET_SIMD128, "simd128" },
  };
  unsigned char buf[256];
  size_t n = 0;
  for (size_t i = 0; i < sizeof (features) / sizeof (features[0])
       && n < sizeof (buf) - 32; i++)
    if (features[i].enabled)
      {
	buf[n++] = 0x2B; /* '+' */
	const char *p = features[i].name;
	while (*p && n < sizeof (buf) - 1)
	  buf[n++] = (unsigned char) *p++;
      }
  if (n > 0)
    {
      fprintf (asm_out_file, "  (@custom \"target_features\" (after code) \"$");
      for (size_t i = 0; i < n; i++)
	fprintf (asm_out_file, "%02x", buf[i]);
      fprintf (asm_out_file, "\")\n");
    }
}

/* Implement TARGET_ASM_FILE_START.  Emit WAT module start.  */

static void
wasm_file_start (void)
{
  fprintf (asm_out_file, "(module\n");
  fprintf (asm_out_file,
	   "  (global $%s (mut i32) (i32.const %d))\n",
	   WASM_STACK_POINTER_NAME, WASM_STACK_POINTER_INIT);
  /* At least one memory is required for i32.load/i32.store (stack in linear memory).  */
  fprintf (asm_out_file, "  (memory %d)\n", WASM_INITIAL_MEMORY_PAGES);
}

/* Implement TARGET_ASM_FILE_END.  Emit WAT module end.  */

static void
wasm_file_end (void)
{
  wasm_emit_producers_and_features ();
  fprintf (asm_out_file, ")\n");
}

/* Implement TARGET_ASM_FUNCTION_PROLOGUE.  Emit __stack_pointer update and
   set the frame-pointer local.  */

static void
wasm_asm_function_prologue (FILE *file)
{
  HOST_WIDE_INT frame_size = wasm_frame_size ();
  if (frame_size == 0)
    return;
  /* FIXME: current_function_decl may be null in some contexts; guard if needed.  */
  tree fntype = TREE_TYPE (current_function_decl);
  int fp_local = wasm_fp_local_index (fntype);

  /* sp = __stack_pointer - frame_size; __stack_pointer = sp;  */
  fprintf (file, "  (global.get $%s)\n", WASM_STACK_POINTER_NAME);
  fprintf (file, "  (i32.const " HOST_WIDE_INT_PRINT_DEC ")\n", frame_size);
  fprintf (file, "  (i32.sub)\n");
  fprintf (file, "  (local.set %d)\n", fp_local);
  fprintf (file, "  (local.get %d)\n", fp_local);
  fprintf (file, "  (global.set $%s)\n", WASM_STACK_POINTER_NAME);
}

/* Implement TARGET_ASM_FUNCTION_EPILOGUE.  Restore __stack_pointer, then
   for (result T) emit (local.get N) so the last instruction leaves the
   return value on the stack, then close the (func ...).  */

static void
wasm_asm_function_epilogue (FILE *file)
{
  HOST_WIDE_INT frame_size = wasm_frame_size ();
  if (frame_size > 0)
    {
      tree fntype = TREE_TYPE (current_function_decl);
      int fp_local = wasm_fp_local_index (fntype);
      fprintf (file, "  (local.get %d)\n", fp_local);
      fprintf (file, "  (i32.const " HOST_WIDE_INT_PRINT_DEC ")\n",
	       frame_size);
      fprintf (file, "  (i32.add)\n");
      fprintf (file, "  (global.set $%s)\n", WASM_STACK_POINTER_NAME);
    }

  if (current_function_decl)
    {
      tree fntype = TREE_TYPE (current_function_decl);
      tree ret_type = TREE_TYPE (fntype);
      if (ret_type && TREE_CODE (ret_type) != VOID_TYPE)
	{
	  machine_mode mode = TYPE_MODE (ret_type);
	  unsigned int regno
	    = SCALAR_FLOAT_MODE_P (mode) ? WASM_FREG0 : WASM_VREG0;
	  /* FIXME: Return value uses regno as WAT local index; with multiple
	     params this is local 0 or 16 which may overlap a param.  */
	  fprintf (file, "  (local.get %u)\n", regno);
	}
    }
  fprintf (file, ")\n");
}

/* WAT: no .global; symbol is in (func $name ...).  */

static void
wasm_globalize_label (FILE *stream ATTRIBUTE_UNUSED,
		      const char *name ATTRIBUTE_UNUSED)
{}

/* WAT: no .ident directive.  */

static void
wasm_output_ident (const char *name ATTRIBUTE_UNUSED)
{}

/* Implement TARGET_FUNCTION_VALUE.  */

static rtx
wasm_function_value (const_tree ret_type,
		     const_tree fn_decl_or_type ATTRIBUTE_UNUSED,
		     bool outgoing ATTRIBUTE_UNUSED)
{
  machine_mode mode = TYPE_MODE (ret_type);
  if (SCALAR_FLOAT_MODE_P (mode))
    return gen_rtx_REG (mode, WASM_FREG0);
  return gen_rtx_REG (mode, WASM_VREG0);
}

/* Implement TARGET_FUNCTION_ARG.  */

static rtx
wasm_function_arg (cumulative_args_t cum_v, const function_arg_info &arg)
{
  CUMULATIVE_ARGS *cum = get_cumulative_args (cum_v);

  if (arg.end_marker_p ())
    return NULL_RTX;

  if (SCALAR_FLOAT_MODE_P (arg.mode))
    return gen_rtx_REG (arg.mode, WASM_FREG0 + *cum);

  return gen_rtx_REG (arg.mode, WASM_VREG0 + *cum);
}

/* Implement TARGET_FUNCTION_ARG_ADVANCE.  */

static void
wasm_function_arg_advance (cumulative_args_t cum_v,
			   const function_arg_info &arg ATTRIBUTE_UNUSED)
{
  CUMULATIVE_ARGS *cum = get_cumulative_args (cum_v);
  *cum += 1;
}

/* Implement TARGET_HARD_REGNO_NREGS.  */

static unsigned int
wasm_hard_regno_nregs (unsigned int regno ATTRIBUTE_UNUSED, machine_mode mode)
{
  return CEIL (GET_MODE_SIZE (mode), UNITS_PER_WORD);
}

/* Implement TARGET_HARD_REGNO_MODE_OK.  */

static bool
wasm_hard_regno_mode_ok (unsigned int regno, machine_mode mode)
{
  if (SCALAR_FLOAT_MODE_P (mode))
    return (regno >= WASM_FREG0 && regno <= WASM_FREG15);

  return (regno <= WASM_VREG15 || regno == WASM_FP || regno == WASM_AP
	  || regno == WASM_SP);
}

/* Implement TARGET_MODES_TIEABLE_P.  */

static bool
wasm_modes_tieable_p (machine_mode mode1, machine_mode mode2)
{
  return (SCALAR_FLOAT_MODE_P (mode1) == SCALAR_FLOAT_MODE_P (mode2));
}

/* Implement TARGET_LEGITIMATE_ADDRESS_P.  */

static bool
wasm_legitimate_address_p (machine_mode mode ATTRIBUTE_UNUSED, rtx x,
			   bool strict, code_helper = ERROR_MARK)
{
  if (REG_P (x))
    {
      if (strict)
	return REGNO_OK_FOR_BASE_P (REGNO (x));
      return true;
    }

  if (GET_CODE (x) == PLUS && REG_P (XEXP (x, 0)) && CONST_INT_P (XEXP (x, 1)))
    {
      if (strict)
	return REGNO_OK_FOR_BASE_P (REGNO (XEXP (x, 0)));
      return true;
    }

  /* Allow (mem (symbol_ref)) for globals emitted as (global $name ...).  */
  if (SYMBOL_REF_P (x))
    return true;

  return false;
}

/* Return the WAT local index for the (freg_index + 1)-th float parameter.
   Params are in order in WAT (local 0, 1, ...), so the k-th float param
   is at local index = its position in the param list.  */

static int
wasm_freg_to_local (tree fntype, unsigned int freg_index)
{
  tree arg_types = TYPE_ARG_TYPES (fntype);
  unsigned int float_seen = 0;
  int k = 0;
  for (tree a = arg_types; a && TREE_VALUE (a) != void_type_node;
       a = TREE_CHAIN (a), k++)
    if (SCALAR_FLOAT_MODE_P (TYPE_MODE (TREE_VALUE (a))))
      {
	if (float_seen == freg_index)
	  return k;
	float_seen++;
      }
  /* Fallback: not a param (e.g. temp), use freg_index as local offset.  */
  return freg_index;
}

/* Return the WAT local index for REGNO.  The frame pointer (WASM_FP) is
   assigned to the first local after params (i.e. nparams).  VREGs map
   to the same index (param k at local k).  FREGs map to the local index
   of the corresponding float param in param order.  */

static int
wasm_regno_to_local (unsigned int regno)
{
  if (!current_function_decl)
    return regno;
  tree fntype = TREE_TYPE (current_function_decl);
  if (regno == WASM_FP)
    return wasm_fp_local_index (fntype);
  if (regno >= WASM_FREG0 && regno <= WASM_FREG15)
    return wasm_freg_to_local (fntype, regno - WASM_FREG0);
  /* TODO: WASM_AP (33) and WASM_SP (34) are not mapped; they are eliminable
     but if they appear in asm output the local index would be wrong.  */
  return regno;
}

/* Print an operand to the assembler.  For WAT we output local index for REG. */

/* WAT comparison opcode suffix for i32 (e.g. eq, ne, lt_s).  */

static const char *
wasm_cmp_opcode (rtx_code code)
{
  switch (code)
    {
    case EQ:
      return "eq";
    case NE:
      return "ne";
    case LT:
      return "lt_s";
    case LE:
      return "le_s";
    case GT:
      return "gt_s";
    case GE:
      return "ge_s";
    case LTU:
      return "lt_u";
    case LEU:
      return "le_u";
    case GTU:
      return "gt_u";
    case GEU:
      return "ge_u";
    default:
      return "eq";
    }
}

void
wasm_print_operand (FILE *file, rtx x, int code)
{
  if (code == 'c' && x && COMPARISON_P (x))
    {
      fprintf (file, "%s", wasm_cmp_opcode (GET_CODE (x)));
      return;
    }

  /* %G: (global.get $name) for load from global.  */
  if (code == 'G' && MEM_P (x) && SYMBOL_REF_P (XEXP (x, 0)))
    {
      fprintf (file, "(global.get $%s)", XSTR (XEXP (x, 0), 0));
      return;
    }

  /* %S: $name for (global.set $name ...).  */
  if (code == 'S' && MEM_P (x) && SYMBOL_REF_P (XEXP (x, 0)))
    {
      fprintf (file, "$%s", XSTR (XEXP (x, 0), 0));
      return;
    }

  switch (GET_CODE (x))
    {
    case REG:
      fprintf (file, "%d", wasm_regno_to_local (REGNO (x)));
      break;
    case MEM:
      wasm_print_operand_address (file, XEXP (x, 0));
      break;
    case CONST_INT:
      fprintf (file, HOST_WIDE_INT_PRINT_DEC, INTVAL (x));
      break;
    default:
      output_addr_const (file, x);
      break;
    }
}

/* Print an operand address to the assembler in WAT form.  */

void
wasm_print_operand_address (FILE *file, rtx addr)
{
  switch (GET_CODE (addr))
    {
    case REG:
      fprintf (file, "(local.get %d)", wasm_regno_to_local (REGNO (addr)));
      break;
    case PLUS:
      if (CONST_INT_P (XEXP (addr, 1)))
	fprintf (file,
		 "(i32.add (local.get %d) (i32.const " HOST_WIDE_INT_PRINT_DEC
		 "))",
		 wasm_regno_to_local (REGNO (XEXP (addr, 0))),
		 INTVAL (XEXP (addr, 1)));
      break;
    default:
      output_addr_const (file, addr);
      break;
    }
}

/* Implement TARGET_RTX_COSTS.  */

static bool
wasm_rtx_costs (rtx x ATTRIBUTE_UNUSED, machine_mode mode ATTRIBUTE_UNUSED,
		int outer_code ATTRIBUTE_UNUSED, int opno ATTRIBUTE_UNUSED,
		int *total, bool speed ATTRIBUTE_UNUSED)
{
  *total = COSTS_N_INSNS (1);
  return true;
}

/* Implement TARGET_FUNCTION_VALUE_REGNO_P.  */

static bool
wasm_function_value_regno_p (const unsigned int regno)
{
  return (regno == WASM_VREG0 || regno == WASM_FREG0);
}

/* Target hook implementations.  */

#undef TARGET_OPTION_OVERRIDE
#define TARGET_OPTION_OVERRIDE wasm_option_override

#undef TARGET_COMPUTE_FRAME_LAYOUT
#define TARGET_COMPUTE_FRAME_LAYOUT wasm_compute_frame_layout

#undef TARGET_FUNCTION_VALUE
#define TARGET_FUNCTION_VALUE wasm_function_value

#undef TARGET_FUNCTION_ARG
#define TARGET_FUNCTION_ARG wasm_function_arg

#undef TARGET_FUNCTION_ARG_ADVANCE
#define TARGET_FUNCTION_ARG_ADVANCE wasm_function_arg_advance

#undef TARGET_HARD_REGNO_NREGS
#define TARGET_HARD_REGNO_NREGS wasm_hard_regno_nregs

#undef TARGET_HARD_REGNO_MODE_OK
#define TARGET_HARD_REGNO_MODE_OK wasm_hard_regno_mode_ok

#undef TARGET_MODES_TIEABLE_P
#define TARGET_MODES_TIEABLE_P wasm_modes_tieable_p

#undef TARGET_LEGITIMATE_ADDRESS_P
#define TARGET_LEGITIMATE_ADDRESS_P wasm_legitimate_address_p

#undef TARGET_RTX_COSTS
#define TARGET_RTX_COSTS wasm_rtx_costs

#undef TARGET_FUNCTION_VALUE_REGNO_P
#define TARGET_FUNCTION_VALUE_REGNO_P wasm_function_value_regno_p

#undef TARGET_DOCUMENTATION_NAME
#define TARGET_DOCUMENTATION_NAME "WebAssembly"

#undef TARGET_ASM_FILE_START
#define TARGET_ASM_FILE_START wasm_file_start

#undef TARGET_ASM_FILE_END
#define TARGET_ASM_FILE_END wasm_file_end

#undef TARGET_ASM_FUNCTION_PROLOGUE
#define TARGET_ASM_FUNCTION_PROLOGUE wasm_asm_function_prologue

#undef TARGET_ASM_FUNCTION_EPILOGUE
#define TARGET_ASM_FUNCTION_EPILOGUE wasm_asm_function_epilogue

#undef TARGET_ASM_SELECT_SECTION
#define TARGET_ASM_SELECT_SECTION wasm_select_section

#undef TARGET_ASM_GLOBALIZE_LABEL
#define TARGET_ASM_GLOBALIZE_LABEL wasm_globalize_label

#undef TARGET_ASM_OUTPUT_IDENT
#define TARGET_ASM_OUTPUT_IDENT wasm_output_ident

/* Build the GCC target.  */

struct gcc_target targetm = TARGET_INITIALIZER;

#include "gt-wasm.h"
