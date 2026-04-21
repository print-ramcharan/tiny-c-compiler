# Tiny-C Cross-Compiler

A multi-phase cross-compiler written in C that translates a subset of the C programming language ("Tiny-C") into standalone 32-bit x86 Linux Assembly (NASM syntax). 

This project was developed on an Apple Silicon (ARM64) macOS host and targets an x86 Linux environment. The cross-compilation pipeline bypasses standard libc dependencies by generating assembly that utilizes direct Linux system calls (e.g., int 0x80).

## Quick Start

### 1. Build the Compiler
Ensure flex, bison, and gcc are installed on the host machine.
```bash
make
```

### 2. Compile a Tiny-C Source File
Execute the compiler against a source C file to generate the AST, intermediate representation, and target assembly.
```bash
./tiny_compiler tests/test.c
```
The resulting assembly will be written to `output.asm`.

### 3. Assemble and Execute (via Docker)
To assemble, link, and execute the x86 assembly on an ARM macOS host, use a Docker container running an i386 Linux environment:
```bash
docker run --rm -v "$(pwd):/app" -w /app i386/ubuntu /bin/bash -c "apt-get update && apt-get install -y nasm binutils && nasm -f elf32 output.asm -o output.o && ld -m elf_i386 output.o -o binary && ./binary"
```

## File Organization

* `src/lexer.l`: Lexical Analyzer. Uses regular expressions to scan C code and generate structural tokens.
* `src/parser.y`: Syntax Analyzer. Defines the grammar rules of Tiny-C. Takes tokens from the Lexer and constructs an Abstract Syntax Tree (AST).
* `src/compiler.h`: Core definitions. Contains structs for the ASTNode, Symbol Table, and IRCode.
* `src/compiler.c`: Backend implementation. Contains the logic for traversing the AST, allocating memory via the Symbol Table, lowering instructions to TAC, running optimization passes, and emitting x86 assembly.
* `src/main.c`: Pipeline orchestrator. Interfaces standard input to Flex, manages phase transitions, and handles debug output.
* `tests/test.c` & `tests/sample.c`: Sample Tiny-C source code files used for testing.

## Compilation Flow Architecture

This compiler isolates logic across a traditional 6-phase pipeline.

```mermaid
flowchart TD
    Source[Source Code: test.c]
    ASM[32-bit x86 NASM: output.asm]

    subgraph Frontend Analysis
        P1[1. Lexical Analysis]
        P2[2. Syntax Analysis]
        P3[3. Semantic Analysis]
    end

    subgraph Backend Synthesis
        P4[4. IR Generation]
        P5[5. Code Optimization]
        P6[6. Target Generation]
    end

    Source --> P1
    P1 -->|Tokens| P2
    P2 -->|AST| P3
    P3 -->|AST & Symbol Table| P4
    P4 -->|Three-Address Code| P5
    P5 -->|Optimized TAC| P6
    P6 --> ASM
```

## The 6 Compilation Phases

### Phase 1: Lexical Analysis
* **Input**: Raw C Source Text.
* **Logic**: Evaluates text against regular expressions defined in `lexer.l`. Discards whitespace and comments, and emits categorized tokens.
* **Output**: Token Stream.

### Phase 2: Syntax Analysis
* **Input**: Token Stream.
* **Logic**: Handled by `parser.y`. Groups tokens according to the defined context-free grammar to construct hierarchical relationships.
* **Output**: Abstract Syntax Tree (AST).

### Phase 3: Semantic Analysis
* **Input**: AST.
* **Logic**: Traverses the AST for declarations and assignments. Populates the Symbol Table to store scope mapping, calculates physical 32-bit stack boundaries (e.g., ebp-4, ebp-8), and verifies variables are declared before use.
* **Output**: Symbol Table.

### Phase 4: Intermediate Code Generation 
* **Input**: AST & Symbol Table.
* **Logic**: Lowers nested logical branches from the AST into a linear sequence of Three-Address Code (TAC). Generates temporary variables for complex expressions.
* **Output**: Three-Address Code (TAC) stream.

### Phase 5: Code Optimization
* **Input**: TAC.
* **Logic**: Executes optimization passes including:
  1. Constant Propagation: Substitutes static variable mappings through mathematical operations.
  2. Constant Folding: statically resolves pure integer equations cleanly at compile time.
  3. Dead Assignment Elimination: Removes redundant or statically useless assignments.
* **Output**: Optimized TAC stream.

### Phase 6: Code Generation (NASM)
* **Input**: Optimized TAC.
* **Logic**: Translates optimized TAC statements into 32-bit x86 instructions (mov, add, sub, int 0x80). Leverages a custom loop structure to emulate `printf` functionality using the `sys_write` syscall. Allocates stack variables dynamically based on the Symbol Table configurations.
* **Output**: `output.asm` file.

## Capabilities & Limitations

### Supported Syntax
* `int main()` core initialization.
* Isolated integer variable declarations (e.g., `int x;`).
* Integer arithmetic (`+`, `-`, `*`, `/`).
* Sequential variable assignments.
* Standard continuous `printf("%d", variable)` calls formatted autonomously without libc.

### Current Limitations
* Variables must be declared and defined on separate lines. Inline initializations (e.g., `int y = 10;`) are not supported natively by the grammar structure.
* No support for loop structures (`while`, `for`) or control flow conditionally (`if`, `else`).
* Operates solely on 32-bit integers. Types such as arrays, structures, strings, and floats are not explicitly supported.
* No support for managing external function declarations outside of `main()`.
