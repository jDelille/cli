%option nounput
%option noinput
%option noyywrap

%{
#include "cli.tab.h"
#include <stdlib.h>
#include <string.h>

extern char *yytext;
int yylex(void);
void yyerror(const char *s);
%}

%%

"create"        { return CREATE; }
"file"          { return FILE_KW; }
"delete"        { return DELETE; }
"recover"       { return RECOVER; }
"empty"         { return EMPTY; }
"trash"         { return TRASH; }
"clear"         { return CLEAR; }
"template"      { return TEMPLATE; }
"install"       { return INSTALL; }
"cft"           { return CFT; }
"--args"        { return ARGS_FLAG; }
"--body"        { return BODY_FLAG; }

[a-zA-Z_][a-zA-Z0-9_.]*  { 
    yylval.string = strdup(yytext);
    return IDENTIFIER;
}

\"([^\"\\]|\\.|\\\n)*\"    {
    yylval.string = strdup(yytext + 1);
    yylval.string[strlen(yylval.string) - 1] = '\0';
    return STRING;
}

'([^'\\]|\\.)*'            {  
    yylval.string = strdup(yytext + 1);
    yylval.string[strlen(yylval.string) - 1] = '\0';
    return STRING;
}

[ \t\r]+      { /* skip whitespace */ }

\n            { return NEWLINE; }

.             { return yytext[0]; }

%%