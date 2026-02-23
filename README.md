# WebAssembly Backend for GCC

A GCC backend for the WebAssembly (wasm32) target. It compiles C/C++ and other languages for wasm32 and emits WebAssembly modules in WAT (WebAssembly Text) format. Binutils `as` and `ld` are not used; the compiler produces the WAT module directly. The goal is to support WebAssembly 2.0.

- **Target triple**: `wasm32-unknown-none`
- **Build**: This repository is built as part of the GCC source tree.
- **Tests**: `make check-gcc RUNTESTFLAGS="--target_board=wasm32-unknown-none gcc.target/wasm/wasm.exp"`

See `gcc/testsuite/gcc.target/wasm/` on the `wasm` branch for working examples.
