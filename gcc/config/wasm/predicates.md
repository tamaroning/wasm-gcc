;; Predicate definitions for WebAssembly.
;; Copyright (C) 2025 Free Software Foundation, Inc.
;;
;; This file is part of GCC.
;;
;; GCC is free software; you can redistribute it and/or modify
;; it under the terms of the GNU General Public License as published by
;; the Free Software Foundation; either version 3, or (at your option)
;; any later version.
;;
;; GCC is distributed in the hope that it will be useful,
;; but WITHOUT ANY WARRANTY; without even the implied warranty of
;; MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
;; GNU General Public License for more details.
;;
;; You should have received a copy of the GNU General Public License
;; along with GCC; see the file COPYING3.  If not see
;; <http://www.gnu.org/licenses/>.

(define_predicate "reg_or_imm_operand"
  (ior (match_operand 0 "register_operand")
       (match_operand 0 "immediate_operand")))

(define_predicate "call_operand"
  (match_code "reg,symbol_ref,const_int,const"))

(define_predicate "wasm_global_mem_operand"
  (and (match_operand 0 "memory_operand")
       (match_code "mem")
       (match_test "SYMBOL_REF_P (XEXP (op, 0))")))
