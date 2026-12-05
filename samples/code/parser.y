%{
#include <stdio.h>
int yylex(void);
%}
%token NUMBER
%%
sum:
	NUMBER '+' NUMBER	{ printf("%d\n", $1 + $3); }
	;
%%
/* The rest is ordinary C. */
int yyerror(const char* message) { return 1; }
