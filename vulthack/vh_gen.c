/* Copyright (c) Jaakko Peltonen, 2000				  */
/* NetHack may be freely redistributed.  See license for details. */

#include <stdlib.h>

#ifdef WIN32
#include "win32api.h"
#else
#include <libgen.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#ifndef O_NOFOLLOW
# define O_NOFOLLOW 0
#endif
#endif	/* WIN32 */

#include "hack.h"
#include "patchlevel.h"

#include "vh_sdl.h"
#include "vh_gen.h"
#include "vh_util.h"
#include "vh_opt.h"
#include "vh_version.h"

/* Remove/undefine this to have all log messages end up in stderr */
#ifndef V_LOG_FILENAME
#define V_LOG_FILENAME "vulthack_log.txt"
#endif

#ifdef V_LOG_FILENAME
/* Open the log for appending.  The game may be installed to run with a group
 * that the player is not in, so be careful about what gets written to: do
 * not follow a link, and accept nothing but an ordinary file. */
static FILE * vh_open_log(void)
{
#ifdef WIN32
    return fopen(V_LOG_FILENAME, "a");
#else
    struct stat st;
    FILE * f;
    int fd = open(V_LOG_FILENAME, O_WRONLY | O_APPEND | O_CREAT | O_NOFOLLOW, 0664);

    if (fd < 0)
        return NULL;

    if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) || st.st_nlink != 1)
    {
        close(fd);
        errno = EPERM;
        return NULL;
    }

    /* the other players of a shared installation append to the same file */
    if (st.st_uid == getuid())
        (void) fchmod(fd, 0664);

    f = fdopen(fd, "a");
    if (!f)
        close(fd);

    return f;
#endif
}
#endif /* V_LOG_FILENAME */



char vh_game_path[1024];

/*--------------------------------------------------------------------------
General functions
--------------------------------------------------------------------------*/

/* the name and version of the game, for the title screen and window title */
const char *vh_version_id(void)
{
    static char id[128];

    /* short on purpose: getversionstring() adds the build date and commit,
     * which is wider than a small window */
    if (!id[0])
        snprintf(id, sizeof(id), "NetHack %d.%d.%d %s", VERSION_MAJOR,
                 VERSION_MINOR, PATCHLEVEL, VH_SUB_ID);

    return id;
}


char *vh_basename(const char *filename)
{
    char *basename,	*basename2;

    basename = strrchr(filename, '/');
    if (basename == NULL)
        basename = (char *) filename;
    else
        basename++;
    basename2 = strrchr(basename, '\\');
    if (basename2 == NULL)
        basename2 = basename;
    else
        basename2++;
    return basename2;
}



/* the name of a data file in a directory of the game's; the caller frees it */
char *vh_make_filename(const char *subdir1, const char *subdir2, const char *name)
{
    return vh_join_path(vh_game_path, subdir1, subdir2, name);
}


/* locate the data dir and chdir there so that data files can be loaded */
int vh_chdir_to_datadir(char * argv0)
{
#if !defined(WIN32) && !defined(CHDIR) && defined(RELOCATEABLE)
    int len = 1024;
    char fullname[1024];
    char testfile[1024];
    char * dir_name;
    int dir_found = 0;

    /* first try some OS-dependant ways of finding where the executable is located */
#if defined(__APPLE__)
    if (_NSGetExecutablePath(fullname, &len) == 0) {
#elif defined(LINUX)
    if ((len = readlink("/proc/self/exe", fullname, sizeof(fullname) - 1)) > 0) {
        /* readlink does not end what it writes */
        fullname[len] = '\0';
#else
    if (0) {
#endif
        dir_name = dirname(fullname);
        snprintf(testfile, 1024, "%s/%s", dir_name, "graphics/gametiles.bin");

        if (access(testfile, R_OK) == 0)
            dir_found = 1;
    }

    /* if that failed, try if argv[0] contains a path we might be able to use */
    if (!dir_found)
    {
        vh_strlcpy(fullname, argv0, sizeof(fullname));
        dir_name = dirname(fullname);
        snprintf(testfile, 1024, "%s/%s", dir_name, "graphics/gametiles.bin");

        if (access(testfile, R_OK) == 0)
            dir_found = 1;
    }

    if (dir_found)
        chdir(dir_name);


/* we need to duplicate this code from unixmain.c here, because
 * otherwise it only runs if CHDIR is defined */
#if defined(VAR_PLAYGROUND)
    len = strlen(VAR_PLAYGROUND);

    fqn_prefix[SCOREPREFIX] = vh_xmalloc(len + 2);
    vh_strlcpy(fqn_prefix[SCOREPREFIX], VAR_PLAYGROUND, len + 2);
    if (fqn_prefix[SCOREPREFIX][len-1] != '/') {
        fqn_prefix[SCOREPREFIX][len] = '/';
        fqn_prefix[SCOREPREFIX][len+1] = '\0';
    }
    fqn_prefix[LEVELPREFIX]   = fqn_prefix[SCOREPREFIX];
    fqn_prefix[SAVEPREFIX]    = fqn_prefix[SCOREPREFIX];
    fqn_prefix[BONESPREFIX]   = fqn_prefix[SCOREPREFIX];
    fqn_prefix[LOCKPREFIX]    = fqn_prefix[SCOREPREFIX];
    fqn_prefix[TROUBLEPREFIX] = fqn_prefix[SCOREPREFIX];
#endif

    return dir_found;

#else
    return 0;
#endif
}


void vh_init_gamepath(void)
{
  /* Get starting directory, and save it for reference */
    /* a directory whose name is longer than that cannot be told apart from
     * a part of it: use names from where the game runs */
    if (!getcwd(vh_game_path, sizeof(vh_game_path)))
        vh_game_path[0] = '\0';
}



/*--------------------------------------------------------------------------
Log file writing
--------------------------------------------------------------------------*/

void vh_write_log_va(int msgtype, const char *file, int line, const char *logmessage, va_list args)
{
    FILE *f = NULL;

    if (logmessage == NULL || *logmessage == '\0')
        return;

#ifdef WIN32
    if (msgtype == V_LOG_ERROR && !iflags.window_inited)
    {
        char buf[1024];

#  ifdef _MSC_VER
#    define vsnprintf _vsnprintf
#  endif
        vsnprintf(buf, sizeof(buf), logmessage, args);
        MessageBox(NULL, buf, NULL, MB_OK);
    }
#endif	/* WIN32 */
    if ((msgtype == V_LOG_NOTE) && (V_LOG_WRITE_NOTE == 0))
        return;
    if ((msgtype == V_LOG_ERROR) && (V_LOG_WRITE_ERROR == 0))
        return;
    if ((msgtype == V_LOG_DEBUG) && (V_LOG_WRITE_DEBUG == 0))
        return;

#ifdef V_LOG_FILENAME
    f = vh_open_log();
    if (!f)
    {
        perror("ERROR: could not open log file " V_LOG_FILENAME
            " for appending");
    }
#endif /* V_LOG_FILENAME */
    if (file != NULL)
    {
        fprintf(f ? : stderr, "[%s: %d] %s: ", vh_basename(file), line,
                msgtype == V_LOG_NOTE ? "Note" :
                msgtype == V_LOG_DEBUG ? "Debug" :
                "ERROR");
    }
    if (msgtype == V_LOG_NETHACK)
        fprintf(f ? : stderr, "[%s]: ", gh.hname ? gh.hname : "NetHack");
    vfprintf(f ? : stderr, logmessage, args);
    if (f) fclose(f);
}


void vh_write_log(int msgtype, const char *file, int line, const char *logmessage, ...)
{
    va_list args;

    va_start(args, logmessage);
    vh_write_log_va(msgtype, file, line, logmessage, args);
    va_end(args);
}


void vh_oom(int do_exit, const char *file, int line)
{
    vh_write_log(V_LOG_ERROR, file, line, "Out of memory!\n");
    if (do_exit)
    {
        vh_exit_graphics_mode();
        exit(1);
    }
}



/* what to do when there is no memory left */
static void vh_nomem_exit(const char *file, int line)
{
    vh_oom(1, file, line);
}


void vh_init_nomem(void)
{
    vh_set_nomem_handler(vh_nomem_exit);
}


/* turn a movement key for the tilted map (vh_rotate_key in vh_util.c) */
int vh_translate_key(int cmd_key)
{
    static int vh_last_translated_key = 0;

    return vh_rotate_key(cmd_key, iflags.num_pad, vh_opts.no_key_translation,
                         &vh_last_translated_key);
}


int vh_numpad_to_hjkl(int cmd_key, int shift)
{
    return vh_keypad_to_letter(cmd_key, shift, iflags.num_pad);
}
