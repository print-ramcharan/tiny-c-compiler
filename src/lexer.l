%{
#include "compiler.h"
#include "parser.tab.h"
#include <stdlib.h>
#include <string.h>
%}

%option noyywrap

%%
"int"       { return INT; }
"printf"    { return PRINT; }
"print"     { return PRINT; }
"return"    { return RETURN; }
[a-zA-Z_][a-zA-Z0-9_]* { yylval.str = strdup(yytext); return ID; }
[0-9]+      { yylval.num = atoi(yytext); return NUM; }
\"[^\"]*\"  { return STRING; }
"#".*       { /* ignore preprocessor directives like #include */ }
"="         { return ASSIGN; }
"+"         { return PLUS; }
"-"         { return MINUS; }
"*"         { return MUL; }
"/"         { return DIV; }
";"         { return SEMI; }
","         { return COMMA; }
"("         { return LPAREN; }
")"         { return RPAREN; }
"{"         { return LBRACE; }
"}"         { return RBRACE; }
[ \t\n\r]+  { /* ignore whitespace */ }
"//".*      { /* ignore comments */ }
.           { printf("Lexical Error: Unknown character '%s'\n", yytext); exit(1); }
%%
