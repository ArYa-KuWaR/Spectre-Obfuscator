# Spectre Obfuscator

LLVM-based code obfuscation tool implementing multiple obfuscation techniques for C/C++ programs.

## Features

### Obfuscation Techniques
- **String Encryption**: XOR-based encryption of string literals with runtime decryption
- **Bogus Control Flow (BCF)**: Inserts fake conditional branches using opaque predicates
- **Bogus Code Insertion**: Adds unreachable dead code paths to confuse static analysis

### Advanced Features
- **Multi-Cycle Obfuscation**: Apply passes multiple times (cascading obfuscation)
- **Cross-Platform Support**: Generate Linux (ELF) and Windows (PE) binaries
- **Detailed Reporting**: File size, MD5 hash, compilation time, and obfuscation statistics

## Requirements

- LLVM 22.0 or later
- Clang compiler
- CMake 3.13+
- MinGW-w64 (for Windows cross-compilation)

## Building

### 1. Build LLVM Plugin
cd plugin/build
cmake ..
make -j4
cp libLLVMMyObfuscator.so ~/llvm-project/build/lib/



### 2. Build Obfuscator Tool
cd tool/build
cmake ..
make -j4


## Usage

./spectre-obfuscator --input <input.cpp> --output <output> [options]



### Options
- `--str-encrypt` - Enable string encryption
- `--bcf` - Enable bogus control flow
- `--bogus-code` - Enable bogus code insertion
- `--cycles <N>` - Number of obfuscation cycles (default: 1)
- `--platform <linux|windows>` - Target platform (default: linux)

### Examples

**Basic obfuscation (Linux):**
./spectre-obfuscator --input program.cpp --output program_obf --str-encrypt --bcf



**Maximum obfuscation with 5 cycles:**
./spectre-obfuscator --input program.cpp --output program_max --str-encrypt --bcf --bogus-code --cycles 5



**Windows executable:**
./spectre-obfuscator --input program.cpp --output program.exe --str-encrypt --bcf --platform windows



## Sample Report

=== Spectre Obfuscator Report ===
Generated: 2025-10-12 02:09:15 IST

[Input/Output]
Input File: test.cpp
Output File: test_obf
Platform: Linux (ELF 64-bit)

[File Attributes]
Size: 16384 bytes (16.00 KB)
MD5 Hash: a3f2e1d4c5b6a7e8f9g0h1i2j3k4l5m6

[Obfuscation Details]
Cycles: 3
Time: 2.34 seconds

[Passes Applied]

str-encrypt

bcf

bogus-code

[Statistics]

STRINGS_ENCRYPTED=1

BCF_BLOCKS_ADDED=1

BOGUS_INSTRUCTIONS=21

FAKE_LOOPS=3



## Architecture

### Plugin Structure
- `StringEncryptionPass.cpp` - XOR encryption of string constants
- `BCFPass.cpp` - Control flow flattening and fake branches
- `BogusCodePass.cpp` - Dead code insertion with opaque predicates
- `MyObfuscatorPlugin.cpp` - LLVM pass registration

### Tool
- `main.cpp` - Command-line interface and compilation pipeline

## License

Educational/Research Project
