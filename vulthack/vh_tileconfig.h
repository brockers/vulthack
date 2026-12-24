/* Copyright (c) Daniel Thaler, 2008                              */
/* NetHack may be freely redistributed.  See license for details. */

#ifndef _vh_tileconfig_h_
#define _vh_tileconfig_h_

void vh_add_tile(int tiletype, char *tilename, char *filename, int xoffset, int yoffset);

void vh_redirect_tile(int tiletype, char *tilename, int redir_tiletype, char *redir_tilename);

void vh_setup_wallstyle(int style_id, char * full_w, char * full_n, char * full_s, char * full_e,
                                   char * half_w, char * half_n, char * half_s, char * half_e);
void vh_setup_edgestyle(int style_id, char *edge01, char *edge02, char *edge03, char *edge04,
                                   char *edge05, char *edge06, char *edge07, char *edge08,
                                   char *edge09, char *edge10, char *edge11, char *edge12);
void vh_setup_floorstyle(int style_id, int x, int y, int *tilearray);

int vh_get_floorstyle_from_name(char* name);
int vh_get_wallstyle_from_name(char *name);
int vh_get_edgestyle_from_name(char *name);

int vh_get_tiletype_from_name(char* name);

int vh_get_tile_index(int type, char * name, int allow_expand);

/* returns the number of lines that were not in order and were left out */
int vh_parse_tileconf(FILE *fp, struct gametiles **gt_ptr);

/* the line of the first of them in the file read last, 0 if there was none */
int vh_tileconf_error_line(void);

extern void yyerror(const char *str);
extern int yyparse();
extern void yyrestart(FILE *fp);
extern int yyparse();
extern int yylex();


typedef struct  {
            int length;
            int *tiles;
        } floortilerow;

#endif
