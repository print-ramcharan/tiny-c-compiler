#include "compiler.h"

extern FILE* yyin;
extern int yyparse();

int main(int argc, char** argv) {
    if (argc < 2) {
        printf("Usage: %s <source.c>\n", argv[0]);
        return 1;
    }

    FILE* f = fopen(argv[1], "r");
    if (!f) {
        printf("Error: Could not open file: %s\n", argv[1]);
        return 1;
    }
    yyin = f;

    printf("=== Compilation Phases (Tiny-C to x86 NASM) ===\n\n");
    
    printf("1. Lexical Analysis\n");
    printf("   -> Tokenization rules established via flex.\n\n");
    
    printf("2. Syntax Analysis\n");
    if (yyparse() != 0) {
        printf("   -> FATAL: Parsing failed. Halting.\n");
        return 1;
    }
    printf("   -> Abstract Syntax Tree successfully generated.\n");
    
    printf("\n   === AST Visualization ===\n");
    print_ast(root, 2);
    printf("   =========================\n\n");

    printf("3. Semantic Analysis\n");
    phase_semantic_analysis(root);
    printf("   -> Scopes analyzed. Type-checking and bounds verified in Symbol Table.\n");
    printf("\n   === Symbol Table ===\n");
    print_symbol_table();
    printf("   ====================\n\n");

    printf("4. Intermediate Code Generation\n");
    phase_ir_generation(root);
    printf("   -> Lowered AST into Three-Address Code format with temporary allocations.\n");
    printf("\n   === TAC Generation ===\n");
    print_tac();
    printf("   ======================\n\n");

    printf("5. Code Optimization\n");
    phase_optimization();
    printf("   -> Executed AST Constant Folding on static segments.\n");
    printf("\n   === Optimized TAC ===\n");
    print_tac();
    printf("   =====================\n\n");

    printf("6. Target Code Generation\n");
    phase_target_code_generation();
    printf("   -> Emitted 32-bit x86 NASM instruction set to 'output.asm'.\n");

    printf("\n=== Compilation Succeeded ===\n");
    return 0;
}
