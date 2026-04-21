#ifndef COMPILER_H
#define COMPILER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Token Types for AST
typedef enum {
    NODE_PROGRAM,
    NODE_FUNC_DECL,
    NODE_VAR_DECL,
    NODE_ASSIGN,
    NODE_ADD,
    NODE_SUB,
    NODE_MUL,
    NODE_DIV,
    NODE_PRINT,
    NODE_IDENTIFIER,
    NODE_NUM
} NodeType;

typedef struct ASTNode {
    NodeType type;
    char* name; // For identifiers
    int value;  // For numbers
    struct ASTNode* left;
    struct ASTNode* right;
    struct ASTNode* next; // For lists of statements
} ASTNode;

// AST Node Creation
ASTNode* create_node(NodeType type, ASTNode* left, ASTNode* right);
ASTNode* create_num_node(int value);
ASTNode* create_id_node(char* name);

void print_ast(ASTNode* node, int depth);

// Symbol Table
typedef struct Symbol {
    char* name;
    int offset; // ebp - offset (dynamic stack allocation)
    struct Symbol* next;
} Symbol;

void insert_symbol(char* name);
Symbol* lookup_symbol(char* name);

// Three-Address Code (TAC)
typedef enum {
    IR_ASSIGN,
    IR_ADD,
    IR_SUB,
    IR_MUL,
    IR_DIV,
    IR_PRINT,
    IR_DECLARE,
    IR_NOP
} IROp;

typedef struct IRCode {
    IROp op;
    char* result;
    char* arg1;
    char* arg2;
    struct IRCode* next;
} IRCode;

void generate_tac(ASTNode* node);

// Exported Globals
extern ASTNode* root;

void print_symbol_table(void);
void print_tac(void);

// Phases
void phase_semantic_analysis(ASTNode* node);
void phase_ir_generation(ASTNode* node);
void phase_optimization(void);
void phase_target_code_generation(void);

#endif
