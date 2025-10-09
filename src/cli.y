%{
#include <stdio.h>
#include <stdlib.h>
#include "cli.tab.h"
#include "commands/commands.h"
#include "commands/template/template.h"

int yylex(void);
void yyerror(const char *s);
%}

%union {
    char *string;
}

%token CREATE FILE_KW DELETE RECOVER EMPTY TRASH CLEAR TEMPLATE INSTALL CFT ARGS_FLAG BODY_FLAG
%token <string> IDENTIFIER PATH STRING
%token NEWLINE

%type <string> type

%%

commands:
      /* empty */
    | commands command NEWLINE { fflush(stdout); }
    | commands command { fflush(stdout); }
;

command:
      create_file_cmd
    | delete_file_cmd
    | recover_file_cmd
    | empty_trash_cmd
    | clear_cmd
    | install_template_cmd
    | create_file_from_template_cmd
;

type:
    IDENTIFIER { $$ = $1; }
;

create_file_cmd:
    CREATE FILE_KW IDENTIFIER type { create_file($3, $4, false); }
;

delete_file_cmd:
    DELETE IDENTIFIER { delete_file($2); }
;

recover_file_cmd:
    RECOVER IDENTIFIER { recover_file($2); }
;

empty_trash_cmd:
    EMPTY TRASH { empty_trash(); }
;

clear_cmd:
    CLEAR { clear(); }
;

install_template_cmd:
    INSTALL TEMPLATE STRING { install_template($3); }
  | INSTALL TEMPLATE IDENTIFIER {
        printf("Error: Template file path needs to be in double quotes: \"%s\"\n", $3); 
    }
  | INSTALL TEMPLATE {
        printf("Usage: install template \"<template_path>\"\n");
  
  } 
;

create_file_from_template_cmd:
      CFT IDENTIFIER IDENTIFIER IDENTIFIER { generate_file_from_template($2, $3, $4, NULL, NULL); }
    | CFT IDENTIFIER IDENTIFIER IDENTIFIER ARGS_FLAG STRING { generate_file_from_template($2, $3, $4, $6, NULL); }
    | CFT IDENTIFIER IDENTIFIER IDENTIFIER ARGS_FLAG IDENTIFIER { generate_file_from_template($2, $3, $4, $6, NULL); }
    | CFT IDENTIFIER IDENTIFIER IDENTIFIER BODY_FLAG STRING { generate_file_from_template($2, $3, $4, NULL, $6); }
    | CFT IDENTIFIER IDENTIFIER IDENTIFIER ARGS_FLAG STRING BODY_FLAG STRING { generate_file_from_template($2, $3, $4, $6, $8); }
    | CFT { 
        printf("Usage: cft <template_name> <file_name> <function_name> <opt-params>\n"); }
;

%%

void yyerror(const char *s) {
    fprintf(stderr, "Parse error: %s\n", s);
    fflush(stderr);
    fflush(stdout);
}