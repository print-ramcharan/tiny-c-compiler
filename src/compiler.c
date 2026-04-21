#include "compiler.h"

// ----------------------------------------------------------------------------
// AST Management
// ----------------------------------------------------------------------------
ASTNode* create_node(NodeType type, ASTNode* left, ASTNode* right) {
    ASTNode* node = (ASTNode*)malloc(sizeof(ASTNode));
    node->type = type;
    node->name = NULL;
    node->value = 0;
    node->left = left;
    node->right = right;
    node->next = NULL;
    return node;
}

ASTNode* create_num_node(int value) {
    ASTNode* node = create_node(NODE_NUM, NULL, NULL);
    node->value = value;
    return node;
}

ASTNode* create_id_node(char* name) {
    ASTNode* node = create_node(NODE_IDENTIFIER, NULL, NULL);
    node->name = strdup(name);
    return node;
}

void print_indent(int depth) {
    for(int i = 0; i < depth; i++) printf("  | ");
}

void print_ast(ASTNode* node, int depth) {
    if (node == NULL) return;
    
    print_indent(depth);
    switch(node->type) {
        case NODE_PROGRAM: printf("[Program]\n"); break;
        case NODE_FUNC_DECL: printf("[FuncDecl]\n"); break;
        case NODE_VAR_DECL: printf("VarDecl\n"); break;
        case NODE_ASSIGN: printf("Assign\n"); break;
        case NODE_ADD: printf("Add\n"); break;
        case NODE_SUB: printf("Sub\n"); break;
        case NODE_MUL: printf("Mul\n"); break;
        case NODE_DIV: printf("Div\n"); break;
        case NODE_PRINT: printf("Print\n"); break;
        case NODE_IDENTIFIER: printf("ID(%s)\n", node->name); break;
        case NODE_NUM: printf("NUM(%d)\n", node->value); break;
        default: printf("[Unknown]\n"); break;
    }
    
    if (node->left) print_ast(node->left, depth + 1);
    if (node->right) print_ast(node->right, depth + 1);
    
    if (node->next) print_ast(node->next, depth);
}

// ----------------------------------------------------------------------------
// Semantic Analysis & Symbol Table
// ----------------------------------------------------------------------------
Symbol* sym_table = NULL;
int current_offset = 0;

void insert_symbol(char* name) {
    if (lookup_symbol(name) != NULL) {
        printf("Semantic Error: Variable '%s' is already declared.\n", name);
        exit(1);
    }
    // Allocate 4 bytes on stack per variable for 32-bit architecture
    current_offset += 4;
    Symbol* s = (Symbol*)malloc(sizeof(Symbol));
    s->name = strdup(name);
    s->offset = current_offset;
    s->next = sym_table;
    sym_table = s;
}

Symbol* lookup_symbol(char* name) {
    Symbol* curr = sym_table;
    while (curr != NULL) {
        if (strcmp(curr->name, name) == 0) {
            return curr;
        }
        curr = curr->next;
    }
    return NULL;
}

void print_symbol_table() {
    Symbol* curr = sym_table;
    if (!curr) {
        printf("  | (Empty)\n");
        return;
    }
    while (curr != NULL) {
        printf("  | Variable: %-10s -> Stack Offset: ebp-%d\n", curr->name, curr->offset);
        curr = curr->next;
    }
}

void phase_semantic_analysis(ASTNode* node) {
    if (node == NULL) return;

    if (node->type == NODE_VAR_DECL) {
        insert_symbol(node->left->name);
    } else if (node->type == NODE_ASSIGN) {
        if (lookup_symbol(node->left->name) == NULL) {
            printf("Semantic Error: Variable '%s' used before declaration.\n", node->left->name);
            exit(1);
        }
        phase_semantic_analysis(node->right);
    } else if (node->type == NODE_PRINT) {
        if (lookup_symbol(node->left->name) == NULL) {
            printf("Semantic Error: Variable '%s' used before declaration.\n", node->left->name);
            exit(1);
        }
    } else if (node->type == NODE_IDENTIFIER) {
        if (lookup_symbol(node->name) == NULL) {
            printf("Semantic Error: Variable '%s' used before declaration.\n", node->name);
            exit(1);
        }
    } else {
        phase_semantic_analysis(node->left);
        phase_semantic_analysis(node->right);
    }
    
    // Process next statement in AST list
    phase_semantic_analysis(node->next);
}

// ----------------------------------------------------------------------------
// Intermediate Code Generation (IR / TAC)
// ----------------------------------------------------------------------------
IRCode* ir_head = NULL;
IRCode* ir_tail = NULL;
int temp_count = 0;

char* new_temp() {
    char buf[16];
    temp_count++;
    sprintf(buf, "t%d", temp_count);
    return strdup(buf);
}

void emit_ir(IROp op, char* result, char* arg1, char* arg2) {
    IRCode* ir = (IRCode*)malloc(sizeof(IRCode));
    ir->op = op;
    ir->result = result ? strdup(result) : NULL;
    ir->arg1 = arg1 ? strdup(arg1) : NULL;
    ir->arg2 = arg2 ? strdup(arg2) : NULL;
    ir->next = NULL;

    if (ir_tail == NULL) {
        ir_head = ir_tail = ir;
    } else {
        ir_tail->next = ir;
        ir_tail = ir;
    }
}

char* generate_tac_expr(ASTNode* node) {
    if (node->type == NODE_NUM) {
        char buf[16];
        sprintf(buf, "%d", node->value);
        return strdup(buf);
    } else if (node->type == NODE_IDENTIFIER) {
        return strdup(node->name);
    } else {
        char* l = generate_tac_expr(node->left);
        char* r = generate_tac_expr(node->right);
        char* t = new_temp();
        IROp op;
        if (node->type == NODE_ADD) op = IR_ADD;
        else if (node->type == NODE_SUB) op = IR_SUB;
        else if (node->type == NODE_MUL) op = IR_MUL;
        else if (node->type == NODE_DIV) op = IR_DIV;
        
        emit_ir(op, t, l, r);
        free(l);
        free(r);
        return t;
    }
}

void generate_tac_stmt(ASTNode* node) {
    if (node == NULL) return;

    if (node->type == NODE_VAR_DECL) {
        emit_ir(IR_DECLARE, node->left->name, NULL, NULL);
    } else if (node->type == NODE_ASSIGN) {
        char* expr_res = generate_tac_expr(node->right);
        emit_ir(IR_ASSIGN, node->left->name, expr_res, NULL);
        free(expr_res);
    } else if (node->type == NODE_PRINT) {
        emit_ir(IR_PRINT, NULL, node->left->name, NULL);
    }
    generate_tac_stmt(node->next);
}

void phase_ir_generation(ASTNode* node) {
    generate_tac_stmt(node);
}

void print_tac() {
    IRCode* curr = ir_head;
    if (!curr) {
        printf("  | (Empty)\n");
        return;
    }
    while (curr != NULL) {
        if (curr->op == IR_NOP) {
            curr = curr->next;
            continue;
        }
        printf("  | ");
        switch(curr->op) {
            case IR_DECLARE: printf("DECLARE %s\n", curr->result); break;
            case IR_ASSIGN: printf("%s = %s\n", curr->result, curr->arg1); break;
            case IR_ADD: printf("%s = %s + %s\n", curr->result, curr->arg1, curr->arg2); break;
            case IR_SUB: printf("%s = %s - %s\n", curr->result, curr->arg1, curr->arg2); break;
            case IR_MUL: printf("%s = %s * %s\n", curr->result, curr->arg1, curr->arg2); break;
            case IR_DIV: printf("%s = %s / %s\n", curr->result, curr->arg1, curr->arg2); break;
            case IR_PRINT: printf("PRINT %s\n", curr->arg1); break;
            default: break;
        }
        curr = curr->next;
    }
}

// ----------------------------------------------------------------------------
// Code Optimization
// ----------------------------------------------------------------------------
int is_number(char* str) {
    if (str == NULL) return 0;
    if (str[0] == '-' || (str[0] >= '0' && str[0] <= '9')) return 1;
    return 0;
}

typedef struct ConstEnv {
    char* name;
    char* value_str;
    struct ConstEnv* next;
} ConstEnv;

void update_env(ConstEnv** env, char* name, char* val) {
    if(!name) return;
    ConstEnv* curr = *env;
    while(curr) {
        if(strcmp(curr->name, name) == 0) {
            if(val) {
                free(curr->value_str);
                curr->value_str = strdup(val);
            } else {
                free(curr->value_str);
                curr->value_str = NULL; // invalidated
            }
            return;
        }
        curr = curr->next;
    }
    if (val) {
        ConstEnv* n = malloc(sizeof(ConstEnv));
        n->name = strdup(name);
        n->value_str = strdup(val);
        n->next = *env;
        *env = n;
    }
}

char* get_env(ConstEnv* env, char* name) {
    if (!name) return NULL;
    while(env) {
        if(strcmp(env->name, name) == 0) {
            return env->value_str;
        }
        env = env->next;
    }
    return NULL;
}

void phase_optimization() {
    int changed = 1;
    while (changed) {
        changed = 0;
        ConstEnv* env = NULL;
        IRCode* curr = ir_head;
        
        while (curr != NULL) {
            if (curr->op == IR_NOP || curr->op == IR_DECLARE) {
                curr = curr->next;
                continue;
            }
            
            // 1. Constant Propagation
            // Substitute arg1 if it is a known static variable
            if (curr->arg1 && !is_number(curr->arg1)) {
                char* val = get_env(env, curr->arg1);
                if (val) {
                    free(curr->arg1);
                    curr->arg1 = strdup(val);
                    changed = 1;
                }
            }
            // Substitute arg2 if it is a known static variable (Excluding Assignments which don't have math arg2)
            if (curr->op != IR_ASSIGN && curr->arg2 && !is_number(curr->arg2)) {
                char* val = get_env(env, curr->arg2);
                if (val) {
                    free(curr->arg2);
                    curr->arg2 = strdup(val);
                    changed = 1;
                }
            }
            
            // 2. Constant Folding
            // If both args are purely numerical, calculate it statically at compile time!
            if ((curr->op == IR_ADD || curr->op == IR_SUB || curr->op == IR_MUL || curr->op == IR_DIV) &&
                curr->arg1 && curr->arg2 && is_number(curr->arg1) && is_number(curr->arg2)) {
                
                int v1 = atoi(curr->arg1);
                int v2 = atoi(curr->arg2);
                int res = 0;
                switch(curr->op) {
                    case IR_ADD: res = v1 + v2; break;
                    case IR_SUB: res = v1 - v2; break;
                    case IR_MUL: res = v1 * v2; break;
                    case IR_DIV: if (v2 != 0) res = v1 / v2; break;
                    default: break;
                }
                
                // Convert complex math operation entirely into a flat assignment
                char buf[32];
                sprintf(buf, "%d", res);
                curr->op = IR_ASSIGN;
                free(curr->arg1);
                if (curr->arg2) free(curr->arg2);
                curr->arg1 = strdup(buf);
                curr->arg2 = NULL;
                changed = 1;
            }
            
            // 3. Redundant / Dead Code Handling
            if (curr->op == IR_ASSIGN) {
                char* existing_val = get_env(env, curr->result);
                // If attempting to assign the exact same value the tracking environment already confirms it holds
                if (existing_val && curr->arg1 && is_number(curr->arg1) && strcmp(existing_val, curr->arg1) == 0) {
                    curr->op = IR_NOP; // Perfectly elimiated Dead Assignment!
                    changed = 1;
                } else if (curr->arg1 && is_number(curr->arg1)) {
                    update_env(&env, curr->result, curr->arg1); // Learn variable constant
                } else {
                    update_env(&env, curr->result, NULL); // Math computed here breaks constant
                }
            } else if (curr->op == IR_ADD || curr->op == IR_SUB || curr->op == IR_MUL || curr->op == IR_DIV) {
                update_env(&env, curr->result, NULL); // Math breaks logic
            }
            
            curr = curr->next;
        }
        
        // Free environment map before possible next iteration loop passes
        while(env) {
            ConstEnv* temp = env;
            env = env->next;
            free(temp->name);
            if (temp->value_str) free(temp->value_str);
            free(temp);
        }
    }
}

// ----------------------------------------------------------------------------
// Target Code Generation (x86 32-bit NASM)
// ----------------------------------------------------------------------------
Symbol* get_or_create_temp(char* temp_name) {
    Symbol* s = lookup_symbol(temp_name);
    if (!s) {
        current_offset += 4;
        Symbol* new_sym = (Symbol*)malloc(sizeof(Symbol));
        new_sym->name = strdup(temp_name);
        new_sym->offset = current_offset; // Dynamically calculated offset
        new_sym->next = sym_table;
        sym_table = new_sym;
        return new_sym;
    }
    return s;
}

void load_operand(FILE* out, char* arg, const char* reg) {
    if (is_number(arg)) {
        fprintf(out, "    mov %s, %s\n", reg, arg);
    } else {
        Symbol* s = get_or_create_temp(arg);
        // Translate allocated stack offset into x86 mov memory access
        fprintf(out, "    mov %s, dword [ebp-%d] ; load %s\n", reg, s->offset, arg);
    }
}

void store_result(FILE* out, char* result, const char* reg) {
    Symbol* s = get_or_create_temp(result);
    // Write value in register back to the tracked memory offset
    fprintf(out, "    mov dword [ebp-%d], %s ; store %s\n", s->offset, reg, result);
}

void phase_target_code_generation() {
    FILE* out = fopen("output.asm", "w");
    if (!out) {
        printf("Failed to open output.asm\n");
        return;
    }

    fprintf(out, "section .data\n");
    fprintf(out, "section .text\n");
    fprintf(out, "    global _start\n\n");
    fprintf(out, "_start:\n");
    
    // standard 32-bit prologue setup
    fprintf(out, "    push ebp\n");
    fprintf(out, "    mov ebp, esp\n");
    // Pre-allocate enough memory on the stack (large payload offset safeguard)
    fprintf(out, "    sub esp, 4096\n\n");

    IRCode* curr = ir_head;
    while (curr != NULL) {
        if (curr->op == IR_NOP || curr->op == IR_DECLARE) {
            // Eliminated/Resolved
        } else if (curr->op == IR_ASSIGN) {
            load_operand(out, curr->arg1, "eax");
            store_result(out, curr->result, "eax");
        } else if (curr->op == IR_ADD) {
            load_operand(out, curr->arg1, "eax");
            load_operand(out, curr->arg2, "ebx");
            fprintf(out, "    add eax, ebx\n");
            store_result(out, curr->result, "eax");
        } else if (curr->op == IR_SUB) {
            load_operand(out, curr->arg1, "eax");
            load_operand(out, curr->arg2, "ebx");
            fprintf(out, "    sub eax, ebx\n");
            store_result(out, curr->result, "eax");
        } else if (curr->op == IR_MUL) {
            load_operand(out, curr->arg1, "eax");
            load_operand(out, curr->arg2, "ebx");
            fprintf(out, "    imul eax, ebx\n");
            store_result(out, curr->result, "eax");
        } else if (curr->op == IR_DIV) {
            load_operand(out, curr->arg1, "eax");
            load_operand(out, curr->arg2, "ebx");
            fprintf(out, "    cdq\n"); // sign extend eax into edx:eax
            fprintf(out, "    idiv ebx\n"); 
            store_result(out, curr->result, "eax");
        } else if (curr->op == IR_PRINT) {
            load_operand(out, curr->arg1, "eax");
            fprintf(out, "    push eax\n");
            fprintf(out, "    call print_num\n");
            fprintf(out, "    add esp, 4\n");
        }
        curr = curr->next;
    }

    // Standard exit (sys_exit 0)
    fprintf(out, "\n    mov esp, ebp\n");
    fprintf(out, "    pop ebp\n");
    fprintf(out, "    mov eax, 1\n"); // sys_exit syscall
    fprintf(out, "    xor ebx, ebx\n");
    fprintf(out, "    int 0x80\n\n");
    
    // Define helper print_num to print an integer and stay strictly dependent free.
    fprintf(out, "print_num:\n");
    fprintf(out, "    push ebp\n");
    fprintf(out, "    mov ebp, esp\n");
    fprintf(out, "    sub esp, 16\n");         // space for digits buffer
    fprintf(out, "    mov eax, [ebp+8]\n");      // argument value
    fprintf(out, "    mov ecx, 10\n"); 
    fprintf(out, "    mov ebx, ebp\n");
    fprintf(out, "    dec ebx\n");
    fprintf(out, "    mov byte [ebx], 10\n");    // newline character trailing
    fprintf(out, "    test eax, eax\n");
    fprintf(out, "    jns .convert\n");          // if positive loop
    fprintf(out, "    neg eax\n");               // else negate inner representation
    fprintf(out, ".convert:\n");
    fprintf(out, "    xor edx, edx\n");
    fprintf(out, "    div ecx\n");               // divide by 10
    fprintf(out, "    add dl, '0'\n");           // get char
    fprintf(out, "    dec ebx\n");
    fprintf(out, "    mov [ebx], dl\n");         // write to string
    fprintf(out, "    test eax, eax\n");
    fprintf(out, "    jnz .convert\n");
    fprintf(out, "    mov eax, [ebp+8]\n");
    fprintf(out, "    test eax, eax\n");
    fprintf(out, "    jns .write\n");            // attach negative sign
    fprintf(out, "    dec ebx\n");
    fprintf(out, "    mov byte [ebx], '-'\n");
    fprintf(out, ".write:\n");
    fprintf(out, "    mov eax, 4\n");            // sys_write
    fprintf(out, "    mov ecx, ebx\n"); 
    fprintf(out, "    mov ebx, 1\n");            // stdout
    fprintf(out, "    mov edx, ebp\n");
    fprintf(out, "    sub edx, ecx\n");          // compute payload buf len
    fprintf(out, "    int 0x80\n");
    fprintf(out, "    leave\n");
    fprintf(out, "    ret\n");

    fclose(out);
}
