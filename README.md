# ISOS – Educational Shared Library Loader (ELF)

A minimal educational loader that maps a shared object in memory and resolves symbols.  
⚠️ **Security note:** encryption in `tools/encrypt_library.c` uses a fixed XOR key and is for demonstration only.  
It must **NOT** be used in production.

## Features
- Basic ELF64 shared library parsing
- Manual mapping and symbol resolution
- Simple demo of library encryption/decryption (XOR-based)
- Example library with exported function

## Project Structure
- `src/` → loader sources
- `include/` → headers (ELF parsing, symbol resolution)
- `tools/` → demo encrypt/decrypt utilities (educational only)
- `library.c` → example exported function

## Prerequisites
- GCC/Clang
- Linux x86_64 (tested)

## Build
```bash
make
```
> Tip: for a clean local tree, run:
```bash
make clean
```

## Run Example
```bash
./isos_loader ./library.so my_library 1
```

## Do **NOT** commit build artifacts
Add these to `.gitignore` before pushing:
```
*.o
*.so
*.dll
*.a
*.lib
*.out
*.exe
*.pdb
*.obj

isos_loader
tools/a.out
library.so
library.so.enc

build/
dist/
artifacts/
```

## Disclaimer
This project is intended **only for educational and research purposes**.  
It demonstrates how ELF shared libraries can be parsed and loaded, not how to design secure systems.  
**Do not use this code in production.**

## License
BSD 3-Clause (see LICENSE)
