;; Machine description for WebAssembly.
;; Copyright (C) 2025 Free Software Foundation, Inc.

;; This file is part of GCC.

;; GCC is free software; you can redistribute it and/or modify
;; it under the terms of the GNU General Public License as published by
;; the Free Software Foundation; either version 3, or (at your option)
;; any later version.

;; GCC is distributed in the hope that it will be useful,
;; but WITHOUT ANY WARRANTY; without even the implied warranty of
;; MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
;; GNU General Public License for more details.

;; You should have received a copy of the GNU General Public License
;; along with GCC; see the file COPYING3.  If not see
;; <http://www.gnu.org/licenses/>.

;; WAT output (wasm.cc) emits after (module):
;;   (@producers (language "LANG" "") (processed-by "GCC" "VERSION"))
;;   (@custom "target_features" (after code) "$hex")  ; +feature names from -m*
;; so that tools (e.g. wasm-opt) can see producer and enabled features.

(include "predicates.md")
(include "constraints.md")

;;;; Instruction Scheduler

(define_automaton "wasm_sched")
(define_cpu_unit "wasm_unit" "wasm_sched")
(define_insn_reservation "wasm_default" 1
  (const_int 1) "wasm_unit")

;;;; Unspecs

(define_c_enum "unspec" [
  UNSPEC_PROLOGUE
  UNSPEC_EPILOGUE
])

;;;; Constants

(define_constants
  [(VREG0_REGNUM	0)
   (FREG0_REGNUM	16)
   (FP_REGNUM		32)
   (AP_REGNUM		33)
   (SP_REGNUM		34)
])

;;;; Attributes

(define_attr "type"
  "unknown,move,alu,load,store,call,branch"
  (const_string "unknown"))

(define_attr "length" ""
  (const_int 4))

(define_asm_attributes
  [(set_attr "type" "unknown")])

;;;; Move patterns

(define_expand "movsi"
  [(set (match_operand:SI 0 "nonimmediate_operand")
	(match_operand:SI 1 "general_operand"))]
  ""
  "")

(define_insn "*movsi"
  [(set (match_operand:SI 0 "nonimmediate_operand" "=r,r,r,r,m,W")
	(match_operand:SI 1 "general_operand"       "r,i,W,m,r,r"))]
  ""
  "@
   (local.set %0 (local.get %1))
   (local.set %0 (i32.const %1))
   (local.set %0 %G1)
   (local.set %0 (i32.load %1))
   (i32.store %0 (local.get %1))
   (global.set %S0 (local.get %1))"
  [(set_attr "type" "move,move,load,load,store,store")])

(define_expand "movdi"
  [(set (match_operand:DI 0 "nonimmediate_operand")
	(match_operand:DI 1 "general_operand"))]
  ""
  "")

(define_insn "*movdi"
  [(set (match_operand:DI 0 "nonimmediate_operand" "=r,r,r,r,m,W")
	(match_operand:DI 1 "general_operand"       "r,i,W,m,r,r"))]
  ""
  "@
   (local.set %0 (local.get %1))
   (local.set %0 (i64.const %1))
   (local.set %0 %G1)
   (local.set %0 (i64.load %1))
   (i64.store %0 (local.get %1))
   (global.set %S0 (local.get %1))"
  [(set_attr "type" "move,move,load,load,store,store")])

(define_expand "movsf"
  [(set (match_operand:SF 0 "nonimmediate_operand")
	(match_operand:SF 1 "general_operand"))]
  ""
  "")

(define_insn "*movsf"
  [(set (match_operand:SF 0 "nonimmediate_operand" "=f,f,f,f,m,W")
	(match_operand:SF 1 "general_operand"       "f,F,W,m,f,f"))]
  ""
  "@
   (local.set %0 (local.get %1))
   (local.set %0 (f32.const %1))
   (local.set %0 %G1)
   (local.set %0 (f32.load %1))
   (f32.store %0 (local.get %1))
   (global.set %S0 (local.get %1))"
  [(set_attr "type" "move,move,load,load,store,store")])

(define_expand "movdf"
  [(set (match_operand:DF 0 "nonimmediate_operand")
	(match_operand:DF 1 "general_operand"))]
  ""
  "")

(define_insn "*movdf"
  [(set (match_operand:DF 0 "nonimmediate_operand" "=f,f,f,f,m,W")
	(match_operand:DF 1 "general_operand"       "f,F,W,m,f,f"))]
  ""
  "@
   (local.set %0 (local.get %1))
   (local.set %0 (f64.const %1))
   (local.set %0 %G1)
   (local.set %0 (f64.load %1))
   (f64.store %0 (local.get %1))
   (global.set %S0 (local.get %1))"
  [(set_attr "type" "move,move,load,load,store,store")])

;;;; Arithmetic (i32)

(define_insn "addsi3"
  [(set (match_operand:SI 0 "register_operand" "=r")
	(plus:SI (match_operand:SI 1 "register_operand" "r")
		 (match_operand:SI 2 "register_operand" "r")))]
  ""
  "(local.set %0 (i32.add (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

(define_insn "subsi3"
  [(set (match_operand:SI 0 "register_operand" "=r")
	(minus:SI (match_operand:SI 1 "register_operand" "r")
		  (match_operand:SI 2 "register_operand" "r")))]
  ""
  "(local.set %0 (i32.sub (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

(define_insn "mulsi3"
  [(set (match_operand:SI 0 "register_operand" "=r")
	(mult:SI (match_operand:SI 1 "register_operand" "r")
		 (match_operand:SI 2 "register_operand" "r")))]
  ""
  "(local.set %0 (i32.mul (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

(define_insn "divsi3"
  [(set (match_operand:SI 0 "register_operand" "=r")
	(div:SI (match_operand:SI 1 "register_operand" "r")
		(match_operand:SI 2 "register_operand" "r")))]
  ""
  "(local.set %0 (i32.div_s (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

(define_insn "udivsi3"
  [(set (match_operand:SI 0 "register_operand" "=r")
	(udiv:SI (match_operand:SI 1 "register_operand" "r")
		 (match_operand:SI 2 "register_operand" "r")))]
  ""
  "(local.set %0 (i32.div_u (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

(define_insn "modsi3"
  [(set (match_operand:SI 0 "register_operand" "=r")
	(mod:SI (match_operand:SI 1 "register_operand" "r")
		(match_operand:SI 2 "register_operand" "r")))]
  ""
  "(local.set %0 (i32.rem_s (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

(define_insn "umodsi3"
  [(set (match_operand:SI 0 "register_operand" "=r")
	(umod:SI (match_operand:SI 1 "register_operand" "r")
		 (match_operand:SI 2 "register_operand" "r")))]
  ""
  "(local.set %0 (i32.rem_u (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

;;;; Bitwise operations (i32)

(define_insn "andsi3"
  [(set (match_operand:SI 0 "register_operand" "=r")
	(and:SI (match_operand:SI 1 "register_operand" "r")
		(match_operand:SI 2 "register_operand" "r")))]
  ""
  "(local.set %0 (i32.and (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

(define_insn "iorsi3"
  [(set (match_operand:SI 0 "register_operand" "=r")
	(ior:SI (match_operand:SI 1 "register_operand" "r")
		(match_operand:SI 2 "register_operand" "r")))]
  ""
  "(local.set %0 (i32.or (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

(define_insn "xorsi3"
  [(set (match_operand:SI 0 "register_operand" "=r")
	(xor:SI (match_operand:SI 1 "register_operand" "r")
		(match_operand:SI 2 "register_operand" "r")))]
  ""
  "(local.set %0 (i32.xor (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

(define_insn "ashlsi3"
  [(set (match_operand:SI 0 "register_operand" "=r")
	(ashift:SI (match_operand:SI 1 "register_operand" "r")
		   (match_operand:SI 2 "register_operand" "r")))]
  ""
  "(local.set %0 (i32.shl (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

(define_insn "ashrsi3"
  [(set (match_operand:SI 0 "register_operand" "=r")
	(ashiftrt:SI (match_operand:SI 1 "register_operand" "r")
		     (match_operand:SI 2 "register_operand" "r")))]
  ""
  "(local.set %0 (i32.shr_s (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

(define_insn "lshrsi3"
  [(set (match_operand:SI 0 "register_operand" "=r")
	(lshiftrt:SI (match_operand:SI 1 "register_operand" "r")
		     (match_operand:SI 2 "register_operand" "r")))]
  ""
  "(local.set %0 (i32.shr_u (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

;;;; Arithmetic (i64)

(define_insn "adddi3"
  [(set (match_operand:DI 0 "register_operand" "=r")
	(plus:DI (match_operand:DI 1 "register_operand" "r")
		 (match_operand:DI 2 "register_operand" "r")))]
  ""
  "(local.set %0 (i64.add (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

(define_insn "subdi3"
  [(set (match_operand:DI 0 "register_operand" "=r")
	(minus:DI (match_operand:DI 1 "register_operand" "r")
		  (match_operand:DI 2 "register_operand" "r")))]
  ""
  "(local.set %0 (i64.sub (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

(define_insn "muldi3"
  [(set (match_operand:DI 0 "register_operand" "=r")
	(mult:DI (match_operand:DI 1 "register_operand" "r")
		 (match_operand:DI 2 "register_operand" "r")))]
  ""
  "(local.set %0 (i64.mul (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

(define_insn "divdi3"
  [(set (match_operand:DI 0 "register_operand" "=r")
	(div:DI (match_operand:DI 1 "register_operand" "r")
		(match_operand:DI 2 "register_operand" "r")))]
  ""
  "(local.set %0 (i64.div_s (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

(define_insn "udivdi3"
  [(set (match_operand:DI 0 "register_operand" "=r")
	(udiv:DI (match_operand:DI 1 "register_operand" "r")
		 (match_operand:DI 2 "register_operand" "r")))]
  ""
  "(local.set %0 (i64.div_u (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

(define_insn "moddi3"
  [(set (match_operand:DI 0 "register_operand" "=r")
	(mod:DI (match_operand:DI 1 "register_operand" "r")
		(match_operand:DI 2 "register_operand" "r")))]
  ""
  "(local.set %0 (i64.rem_s (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

(define_insn "umoddi3"
  [(set (match_operand:DI 0 "register_operand" "=r")
	(umod:DI (match_operand:DI 1 "register_operand" "r")
		 (match_operand:DI 2 "register_operand" "r")))]
  ""
  "(local.set %0 (i64.rem_u (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

;;;; Bitwise operations (i64)

(define_insn "anddi3"
  [(set (match_operand:DI 0 "register_operand" "=r")
	(and:DI (match_operand:DI 1 "register_operand" "r")
		(match_operand:DI 2 "register_operand" "r")))]
  ""
  "(local.set %0 (i64.and (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

(define_insn "iordi3"
  [(set (match_operand:DI 0 "register_operand" "=r")
	(ior:DI (match_operand:DI 1 "register_operand" "r")
		(match_operand:DI 2 "register_operand" "r")))]
  ""
  "(local.set %0 (i64.or (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

(define_insn "xordi3"
  [(set (match_operand:DI 0 "register_operand" "=r")
	(xor:DI (match_operand:DI 1 "register_operand" "r")
		(match_operand:DI 2 "register_operand" "r")))]
  ""
  "(local.set %0 (i64.xor (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

(define_insn "ashldi3"
  [(set (match_operand:DI 0 "register_operand" "=r")
	(ashift:DI (match_operand:DI 1 "register_operand" "r")
		   (match_operand:DI 2 "register_operand" "r")))]
  ""
  "(local.set %0 (i64.shl (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

(define_insn "ashrdi3"
  [(set (match_operand:DI 0 "register_operand" "=r")
	(ashiftrt:DI (match_operand:DI 1 "register_operand" "r")
		     (match_operand:DI 2 "register_operand" "r")))]
  ""
  "(local.set %0 (i64.shr_s (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

(define_insn "lshrdi3"
  [(set (match_operand:DI 0 "register_operand" "=r")
	(lshiftrt:DI (match_operand:DI 1 "register_operand" "r")
		     (match_operand:DI 2 "register_operand" "r")))]
  ""
  "(local.set %0 (i64.shr_u (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

;;;; Floating-point arithmetic (f32)

(define_insn "addsf3"
  [(set (match_operand:SF 0 "register_operand" "=f")
	(plus:SF (match_operand:SF 1 "register_operand" "f")
		 (match_operand:SF 2 "register_operand" "f")))]
  ""
  "(local.set %0 (f32.add (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

(define_insn "subsf3"
  [(set (match_operand:SF 0 "register_operand" "=f")
	(minus:SF (match_operand:SF 1 "register_operand" "f")
		  (match_operand:SF 2 "register_operand" "f")))]
  ""
  "(local.set %0 (f32.sub (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

(define_insn "mulsf3"
  [(set (match_operand:SF 0 "register_operand" "=f")
	(mult:SF (match_operand:SF 1 "register_operand" "f")
		 (match_operand:SF 2 "register_operand" "f")))]
  ""
  "(local.set %0 (f32.mul (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

(define_insn "divsf3"
  [(set (match_operand:SF 0 "register_operand" "=f")
	(div:SF (match_operand:SF 1 "register_operand" "f")
		(match_operand:SF 2 "register_operand" "f")))]
  ""
  "(local.set %0 (f32.div (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

;;;; Floating-point arithmetic (f64)

(define_insn "adddf3"
  [(set (match_operand:DF 0 "register_operand" "=f")
	(plus:DF (match_operand:DF 1 "register_operand" "f")
		 (match_operand:DF 2 "register_operand" "f")))]
  ""
  "(local.set %0 (f64.add (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

(define_insn "subdf3"
  [(set (match_operand:DF 0 "register_operand" "=f")
	(minus:DF (match_operand:DF 1 "register_operand" "f")
		  (match_operand:DF 2 "register_operand" "f")))]
  ""
  "(local.set %0 (f64.sub (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

(define_insn "muldf3"
  [(set (match_operand:DF 0 "register_operand" "=f")
	(mult:DF (match_operand:DF 1 "register_operand" "f")
		 (match_operand:DF 2 "register_operand" "f")))]
  ""
  "(local.set %0 (f64.mul (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

(define_insn "divdf3"
  [(set (match_operand:DF 0 "register_operand" "=f")
	(div:DF (match_operand:DF 1 "register_operand" "f")
		(match_operand:DF 2 "register_operand" "f")))]
  ""
  "(local.set %0 (f64.div (local.get %1) (local.get %2)))"
  [(set_attr "type" "alu")])

;;;; Branches and jumps

(define_insn "jump"
  [(set (pc)
	(label_ref (match_operand 0 "" "")))]
  ""
  "(br %l0)"
  [(set_attr "type" "branch")])

(define_insn "indirect_jump"
  [(set (pc)
	(match_operand:SI 0 "register_operand" "r"))]
  ""
  "(br_table 0 (local.get %0))"
  [(set_attr "type" "branch")])

(define_insn "cbranchsi4"
  [(set (pc)
	(if_then_else (match_operator 0 "comparison_operator"
		       [(match_operand:SI 1 "register_operand" "r")
			(match_operand:SI 2 "register_operand" "r")])
		      (label_ref (match_operand 3 "" ""))
		      (pc)))]
  ""
  "(br_if %l3 (i32.%c0 (local.get %1) (local.get %2)))"
  [(set_attr "type" "branch")])

;;;; NOP

(define_insn "nop"
  [(const_int 0)]
  ""
  "(nop)"
  [(set_attr "type" "alu")])

;;;; Prologue and Epilogue

(define_expand "prologue"
  [(const_int 0)]
  ""
{
  wasm_expand_prologue ();
  DONE;
})

(define_expand "epilogue"
  [(const_int 0)]
  ""
{
  wasm_expand_epilogue ();
  DONE;
})
