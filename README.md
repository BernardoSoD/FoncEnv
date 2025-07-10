# FonC Compiler using FlexBison

This is a compiler for the FonC language, created by Bernardo Duarte, implemented in C using FlexBison.

## Installation

For Linux you need flex and bison dependencies installed. For Windows you need MSYS2 collection installed. Then type in cmd:
```bash
make lin # for linux or
make win # for windows
```

## Usage

```bash
./compiler <source_code_file.fc>
```

With this command the compiler will try to compile the source code file provided and, if successful, will interpret it (the interpreter for the language is also here). Every compilation warning, or errors, will the printed out before the program output. After it will be printed out the size of the program by "InstructionCount" (number of 4 bytes blocks in the intermediate code).

The compiler also writes the intermediate code in a file named "codigoSaida.prog", this is not a source code file, this is a binary file with the intermediate code that can be run solely by the interpreter (atm you can't call it directly).

You can use the flag **-d** to also see the intermediate code generated and **-s** to see the symbol table at the end of compilation. The flag **-S** can also be used for the complete symbol table (with internal functions, functions that come from the interpreter natively).

## Known issues

- The compiler outputs a blank line for every line it read;
- There's no "else if" implemented, yet;
- The compiler doesnt know how to count the line where some error happened :'(

## Examples

There's a folder filled with programs written in the FonC language, showcasing the features or some error detections from the compiler/interpreter.

# How to Contribute

## Steps to run the build in the recommended environment (VS Code + Clang):
- Install VS Code
- Install Msys2
    Run:
      pacman -S mingw-w64-x86_64-clang mingw-w64-x86_64-clang-tools-extra
- Add clangd folder location on your OS PATH variables (C:\msys64\mingw64\bin for me)
- Install Better Comments (comment stylings), CodeLLDB (recommended debugger) and clangd (language completion, warnings and other nice features) extensions in VS Code
- Install Chocolatey
    Run:
      choco install make
- Install CCache and add it to your OS PATH variables

Now you can run 'make win' in this folder to build the Fonc compiler/interpreter executable in Windows