%{
#include <stdio.h>
%}
// A tiny scanner.
%%
[0-9]+		{ printf("number %s\n", yytext); }
.|\n		{ return 0; }
%%
int main() { return yylex(); }
