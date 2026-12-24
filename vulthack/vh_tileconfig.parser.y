/* Copyright (c) Daniel Thaler, 2008                              */
/* NetHack may be freely redistributed.  See license for details. */

/*
 * this is the parser for the tile configuration file; it recognizes the following
 * constructs and calls an associated function in vh_tileconfig.c for each
 *  - tile specification (vh_add_tile)
 *  - tile redirection (vh_redirect_tile)
 *  - wall style specification (vh_setup_wallstyle)
 *  - edge style specification (vh_setup_wallstyle)
 *  - floor style specification (vh_setup_wallstyle)
 */
%{
#include <stdio.h>
#include "vh_types.h"
#include "vh_tile.h"
#include "vh_tileconfig.h"
#include "vh_util.h"

int yywrap()
{
    return 1;
}

#define YYERROR_VERBOSE 1

%}


%union
{
        int number;
        char *string;
        struct {
            int type;
            char *name;
        } tileinfo;
        floortilerow row;
        struct {
            int rowcount;
            floortilerow *rows;
        } floorarray;
}

%token EOL REFERENCE WALLSTYLE EDGESTYLE FLOORSTYLE
%token <number> NUMBER
%token <string> STRING
%token <string> IDENTIFIER
%type <tileinfo> tile_id
%type <row> floortilerow
%type <floorarray> floortilearray


/* what a line that is not in order leaves behind */
%destructor { free($$); } <string>
%destructor { free($$.name); } <tileinfo>
%destructor { free($$.tiles); } <row>
%destructor {
    int n;
    for (n = 0; n < $$.rowcount; n++)
        free($$.rows[n].tiles);
    free($$.rows);
} <floorarray>

%start lines

%%
lines           : /* nothing */
                | lines line
                ;

line            : EOL
                | specline
                | redirline
                | wallsline
                | edgeline
                | floorline
                  /* a line that is not in order: yyerror has said so; go
                   * on with the next line */
                | error EOL
                {
                    yyerrok;
                }
                ;

                /* normal tile specification */
specline        : tile_id '=' STRING NUMBER NUMBER EOL 
                {
                    vh_add_tile($1.type, $1.name, $3, $4, $5);
                    free($1.name); free($3);
                }
                ;

                /* redirection for a tile that does not exist */
redirline       : tile_id REFERENCE tile_id EOL
                {
                    vh_redirect_tile($1.type, $1.name, $3.type, $3.name);
                    free($1.name); free($3.name);
                }
                ;

                /* wallstyle specification: 2 groups of 4 tiles as parameters (full height and half height) */
wallsline       : WALLSTYLE '(' STRING ')' '=' '(' IDENTIFIER IDENTIFIER IDENTIFIER IDENTIFIER ')'
                                               '(' IDENTIFIER IDENTIFIER IDENTIFIER IDENTIFIER ')' EOL
                {
                    vh_setup_wallstyle(vh_get_wallstyle_from_name($3), $7,  $8,  $9,  $10, $13, $14, $15, $16);
                    free($3);
                    free($7); free($8); free($9); free($10); free($13); free($14); free($15); free($16);
                }
                ;

                /* edgestyle specification: takes 12 tiles as parameters */
edgeline        : EDGESTYLE '(' STRING ')' '=' '(' IDENTIFIER IDENTIFIER IDENTIFIER IDENTIFIER IDENTIFIER IDENTIFIER
                                                   IDENTIFIER IDENTIFIER IDENTIFIER IDENTIFIER IDENTIFIER IDENTIFIER')' EOL
                {
                    vh_setup_edgestyle(vh_get_edgestyle_from_name($3), $7,  $8,  $9,  $10, $11, $12, $13, $14, $15, $16, $17, $18);
                    free($3);
                    free($7); free($8); free($9); free($10); free($11); free($12); free($13); free($14); free($15); free($16); free($17); free($18);
                }
                ;

                /* define a floorstyle, ie an X*Y pattern of tiles */
floorline       : FLOORSTYLE '(' STRING ')' '=' '(' NUMBER NUMBER floortilearray ')' EOL
                {
                    int i, j, ok = 1;

                    /* The end of the line has been read, so a style that is
                     * not in order is reported and left out here: YYERROR
                     * would skip to the end of the next line as well. */

                    /* an unknown name is reported there */
                    int style_id = vh_get_floorstyle_from_name($3);

                    if (style_id == -1)
                        ok = 0;
                    else if ($7 < 1 || $8 < 1 || $9.rowcount != $8)
                    {
                        yyerror("a floor style needs as many rows as it says");
                        ok = 0;
                    }
                    else
                        for (i = 0; i < $8 && ok; i++)
                            if ($9.rows[i].length != $7)
                            {
                                yyerror("each row of a floor style needs as many tiles as it says");
                                ok = 0;
                            }

                    if (ok)
                    {
                        int *tilearray = vh_xcalloc((size_t) $7 * $8, sizeof(int));

                        for (i = 0; i < $8; i++)
                            for (j = 0; j < $7; j++)
                                tilearray[i * $7 + j] = $9.rows[i].tiles[j];

                        vh_setup_floorstyle(style_id, $7, $8, tilearray);
                    }

                    for (i = 0; i < $9.rowcount; i++)
                        free($9.rows[i].tiles);
                    free($9.rows);
                    free($3);
                }
                ;

floortilearray  : '(' floortilerow ')' /* first or only row of a floor array */
                {
                    $$.rowcount = 1;
                    $$.rows = vh_xmalloc(sizeof(floortilerow));
                    $$.rows[0] = $2;
                }
                | floortilearray '(' floortilerow ')' /* following rows */
                {
                    $$.rows = $1.rows;
                    $$.rowcount = $1.rowcount;

                    $$.rowcount++;
                    $$.rows = vh_xrealloc($$.rows, $$.rowcount, sizeof(floortilerow));
                    $$.rows[$$.rowcount - 1] = $3;
                }
                ;

floortilerow    : IDENTIFIER
                {
                    /* get tile index returns -1 for unknown identifiers */
                    int tile = vh_get_tile_index(TT_FLOOR, $1, 0);

                    if (tile == -1)
                    {
                        yyerror("a floor style names a floor tile that is not defined");
                        YYERROR;
                    }

                    $$.length = 1;
                    $$.tiles = vh_xmalloc(sizeof(int));
                    $$.tiles[0] = tile;
                    free($1);
                }
                | floortilerow IDENTIFIER
                {
                    int tile = vh_get_tile_index(TT_FLOOR, $2, 0);

                    if (tile == -1)
                    {
                        yyerror("a floor style names a floor tile that is not defined");
                        YYERROR;
                    }

                    $$.length = $1.length + 1;
                    $$.tiles = vh_xrealloc($1.tiles, $$.length, sizeof(int));
                    $$.tiles[$$.length - 1] = tile;
                    free($2);
                }
                ;

                /* tiles are referred to in the form foo.bar (object.SPEAR, monster.PM_MASTER_LICH, etc) */
tile_id         : IDENTIFIER '.' IDENTIFIER
                {
                    $$.type = vh_get_tiletype_from_name($1);
                    $$.name = $3;
                    free($1);
                }
                ;

%%
