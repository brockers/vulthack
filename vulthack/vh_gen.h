/* Copyright (c) Jaakko Peltonen, 2000				  */
/* NetHack may be freely redistributed.  See license for details. */

#ifndef _vh_gen_h_
#define _vh_gen_h_

/*--------------------------------------------------------------------------
 General functions
--------------------------------------------------------------------------*/

#include <stdarg.h>

#ifndef __attribute__
#ifndef __GNUC__
#  define __attribute__(x)
#endif
#endif

/* Definitions */
#define V_LOG_ERROR 1
#define V_LOG_NOTE 2
#define V_LOG_DEBUG 3
#define V_LOG_NETHACK 4
#define V_LOG_WRITE_ERROR 1
#define V_LOG_WRITE_NOTE 1
#define V_LOG_WRITE_DEBUG 0

#define OOM(do_exit) vh_oom(do_exit, __FILE__, __LINE__)

/* the directory the game's data files are in */
extern char vh_game_path[1024];

extern char *vh_basename(const char *filename);
extern const char *vh_version_id(void);
extern char *vh_make_filename(const char *subdir1, const char *subdir2, const char *name);
extern void vh_init_gamepath(void);

extern void vh_write_log(int msgtype, const char *file,
                    int line, const char * logmessage, ...) __attribute__ ((format(printf, 4, 5)));

extern void vh_write_log_va(int msgtype, const char *file, int line,
                                  const char * logmessage, va_list args);
extern void vh_oom(int do_exit, const char *file, int line);
extern void vh_init_nomem(void);

extern int vh_chdir_to_datadir(char * argv0);

extern int vh_translate_key(int cmd_key);
extern int vh_numpad_to_hjkl(int cmd_key, int shift);


#endif
