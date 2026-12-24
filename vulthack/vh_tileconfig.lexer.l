/* Copyright (c) Daniel Thaler, 2008                              */
/* NetHack may be freely redistributed.  See license for details. */
%{

#include "vh_types.h"
#include "vh_tile.h"
#include "vh_tileconfig.h"
#include "vh_util.h"
#include "vh_tileconfig.parser.h"

int line_number = 1;

%}

%%
=>                      { return REFERENCE; }
WALLSTYLE               { return WALLSTYLE; }
EDGESTYLE               { return EDGESTYLE; }
FLOORSTYLE              { return FLOORSTYLE; }

#[^\n]*                 ; /* a comment (discarded) */
([+]|[-])?[0-9]+        { yylval.number = atoi(yytext); return NUMBER; }
[a-zA-Z][a-zA-Z0-9_]+   { yylval.string = vh_xstrdup(yytext); return IDENTIFIER; }
\"[^"\n]*\"             { yylval.string = vh_xstrdup(yytext+1); yylval.string[yyleng-2] = '\0'; return STRING; }
[ \t]                   ; /* whitespace (discarded) */
\\\r?\n                 { line_number++; } /* escaped line break */
\r?\n                   { line_number++; return EOL; }
.                       { return (int) yytext[0]; } /* everything else is passed to the parser character-by-character */
%%