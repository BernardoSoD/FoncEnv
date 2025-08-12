# FonC Compiler/Interpreter using FlexBison

This is a compiler, and interpreter, for the FonC language, created by Bernardo Duarte, implemented in C using FlexBison.

## Usage

```bash
./compiler <source_code_file.fc> [flags]
```

With this command the compiler will try to compile the source code file provided and, if successful, will interpret it. Every compilation warning, or errors, will the printed out before the program output. Then will be printed out the size of the program by "InstructionCount" (number of 4 bytes blocks in the intermediate code).

The compiler also writes the intermediate code in a file named "codigoSaida.prog". Repeating, this is not a source code file, this is a binary file with the intermediate code that can be run solely by the interpreter.

You can use the flag **-d** to, after successful compilation, also see the intermediate code generated printed out. **-s** to see the symbol table printed out at the end of compilation. **-S** can also be used for the complete symbol table (with internal functions, functions that come from the interpreter natively). **-l** so the program generates a "log.txt" file during compilation for debugging reasons. **-i** to avoid compilation and just interpret "codigoSaida.prog" file. **-v** to compile with array/pointer validation checks and also makes the compiler run everything that can be run in compilation time.

## Examples

There's a folder filled with programs written in the FonC language, showcasing the features, test cases or some error detections from the compiler/interpreter.

# How to Build

## Steps to run the build in the recommended environment (Windows + VS Code + Clang):

- Install VS Code
- Install Msys2
- Run in msys2 environment: pacman -S mingw-w64-x86_64-clang mingw-w64-x86_64-clang-tools-extra
- Add clangd folder location on your OS PATH variables (C:\msys64\mingw64\bin for me)
- Install Better Comments (comment stylings), CodeLLDB (recommended debugger) and clangd (language completion, warnings and other nice features) extensions in VS Code
- Install Chocolatey
- Run in it: choco install make
- Install CCache and add it to your OS PATH variables

Now you can run 'make win' in this folder to build the Fonc compiler/interpreter executable in Windows