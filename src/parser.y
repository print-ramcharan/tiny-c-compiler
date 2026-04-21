%{
#include "compiler.h"
#include <stdio.h>
#include <stdlib.h>

void yyerror(const char *s);
int yylex(void);

ASTNode* root = NULL;
%}

%union {
    int num;
    char* str;
    struct ASTNode* node;
}

%token INT PRINT RETURN STRING
%token <str> ID
%token <num> NUM
%token ASSIGN PLUS MINUS MUL DIV SEMI LPAREN RPAREN LBRACE RBRACE COMMA

%type <node> program main_func stmt_list stmt expr var_decl assign_stmt print_stmt return_stmt

%left PLUS MINUS
%left MUL DIV

%%

program: main_func { root = $1; }
       | stmt_list { root = $1; }
       ;

main_func: INT ID LPAREN RPAREN LBRACE stmt_list RBRACE { $$ = $6; }
         ;

stmt_list: stmt { $$ = $1; }
         | stmt stmt_list { if($1!=NULL) { $1->next = $2; $$ = $1; } else { $$ = $2; } }
         ;

stmt: var_decl { $$ = $1; }
    | assign_stmt { $$ = $1; }
    | print_stmt { $$ = $1; }
    | return_stmt { $$ = $1; }
    ;

return_stmt: RETURN expr SEMI { $$ = NULL; } 
           ;

var_decl: INT ID SEMI { 
            $$ = create_node(NODE_VAR_DECL, create_id_node($2), NULL); 
          }
        ;

assign_stmt: ID ASSIGN expr SEMI {
               $$ = create_node(NODE_ASSIGN, create_id_node($1), $3);
             }
           ;

print_stmt: PRINT LPAREN STRING COMMA ID RPAREN SEMI {
              $$ = create_node(NODE_PRINT, create_id_node($5), NULL);
            }
          | PRINT LPAREN ID RPAREN SEMI {
              $$ = create_node(NODE_PRINT, create_id_node($3), NULL);
            }
          | PRINT ID SEMI {
              $$ = create_node(NODE_PRINT, create_id_node($2), NULL);
            }
          ;

expr: expr PLUS expr  { $$ = create_node(NODE_ADD, $1, $3); }
    | expr MINUS expr { $$ = create_node(NODE_SUB, $1, $3); }
    | expr MUL expr   { $$ = create_node(NODE_MUL, $1, $3); }
    | expr DIV expr   { $$ = create_node(NODE_DIV, $1, $3); }
    | NUM             { $$ = create_num_node($1); }
    | ID              { $$ = create_id_node($1); }
    ;

%%

void yyerror(const char *s) {
    fprintf(stderr, "Syntax Error: %s\n", s);
}
