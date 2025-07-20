%{

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "src/symbolTable.h"
#include "compiler.tab.h"
static int next_column = 1;
int line = 1;
int column = 1;
#define HANDLE_CL do{ \
        column = next_column; \
        next_column += strlen(yytext); \
    }while(0)
%}

%option nounput
%option noinput

integer     (-?[0-9]+)
real        (-?[0-9]*\.[0-9]+)
alphanum    ([a-zA-Z][a-zA-Z0-9]*)
fonc        ([a-zA-Z][a-zA-Z0-9]*\()
pointer     ([a-zA-Z][a-zA-Z0-9]*\*+)
string      (\"[^\"]*[\"\n])
character   ('(.|..)')
comment     (\/\/.*)

%%

data\(         { HANDLE_CL; return (DATAKEYWORD); }
new\(          { HANDLE_CL; return (NEWKEYWORD); }
set\(          { HANDLE_CL; return (SETKEYWORD); }
fonc\(         { HANDLE_CL; return (FONCKEYWORD); }
type\(         { HANDLE_CL; return (TYPEKEYWORD); }
main\(         { HANDLE_CL; return (MAINKEYWORD); }
ret\(          { HANDLE_CL; return (RETKEYWORD); }
if\(           { HANDLE_CL; return (IFKEYWORD); }
while\(        { HANDLE_CL; return (WHILEKEYWORD); }
array\(        { HANDLE_CL; return (ARRAYKEYWORD); }
break\(\)      { HANDLE_CL; return (BREAKKEYWORD); }
void           { HANDLE_CL; return (VOIDKEYWORD); }
\[             { HANDLE_CL; return (OPENSQBRACKETS); }
\]             { HANDLE_CL; return (CLOSESQBRACKETS); }
\&             { HANDLE_CL; return (AMPERSAND); }
"\n"           { HANDLE_CL; line++; next_column = 1; column = 1; }
\,             { HANDLE_CL; return (COMMA); }
{integer}      { HANDLE_CL; yylval.number = atoll(yytext); return (INTEGER);}
{real}         { HANDLE_CL; yylval.real = atof(yytext); return (REAL);}
{alphanum}	   { HANDLE_CL; sscanf(yytext, "%s", yylval.name); return (ALPHANUM);}
{fonc}	       { HANDLE_CL; sscanf(yytext, "%s", yylval.name); return (FONC);}
{pointer}	   { HANDLE_CL; sscanf(yytext, "%s", yylval.name); return (POINTER);}
{string}	   { 
    HANDLE_CL; 
    for (u32 i = 0; i < yyleng; i++){
        if (iscntrl(yytext[i]))
            return (ERROR);
    }
    yylval.name2 = strdup(yytext);
    return (STRING);
}
{character}    { 
    HANDLE_CL; 
    if (strlen(yytext) == 4){ // escaped character
        if (yytext[1] != '\\')
            return (ERROR);
        yylval.character = parseChar(&yytext[1], NULL);
    } else {
        yylval.character = yytext[1];
    }
    return (CHARACTER); 
}
\)             { HANDLE_CL; return (CLOSINGPARENTHESIS);}
\(             { HANDLE_CL; return (OPENINGPARENTHESIS);}
\{             { HANDLE_CL; return (OPENBRACKETS);}
\}             { HANDLE_CL; return (CLOSEBRACKETS);}
\.             { HANDLE_CL; return (DOT); }
{comment}      { HANDLE_CL; }
.      		   { HANDLE_CL; }

%%