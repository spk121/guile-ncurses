/*
  type.c

  Copyright 2009, 2010, 2011, 2014, 2016, 2019, 2026 Free Software Foundation, Inc.

  This file is part of GNU Guile-Ncurses.

  Guile-Ncurses is free software: you can redistribute it and/or modify
  it under the terms of the GNU Lesser General Public License as
  published by the Free Software Foundation, either version 3 of the
  License, or (at your option) any later version.

  Guile-Ncurses is distributed in the hope that it will be useful, but
  WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
  Lesser General Public License for more details.

  You should have received a copy of the GNU Lesser General Public
  License along with Guile-Ncurses.  If not, see
  <http://www.gnu.org/licenses/>.
*/

#define _GNU_SOURCE
#include <config.h>

#include <assert.h>
#include <errno.h>
#include <libguile.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#if HAVE_CURSES_H
#include <curses.h>
#elif HAVE_NCURSES_CURSES_H
#include <ncurses/curses.h>
#elif HAVE_NCURSESW_CURSES_H
#include <ncursesw/curses.h>
#else
#error "No curses.h file included"
#endif

#include "gucuconfig.h"
#include "type.h"
#include "unicode.h"

/* The maximum number of characters in a complex character */
#ifdef HAVE_NCURSESW
#define GUCU_CCHARW_MAX (CCHARW_MAX)
#else
#define GUCU_CCHARW_MAX (5)
#endif

static SCM screen_fo_type;
SCM window_fo_type;

static void gc_free_screen (SCM x);

static SCM gucu_window_equalp (SCM x1, SCM x2);
static void gc_free_window (SCM x);

/* attr -- character attributes, bit flags packed into an unsigned:
   probably uint32 */

int
_scm_is_attr (SCM x)
{
  return scm_is_integer (x);
}

attr_t
_scm_to_attr (SCM x)
{
  if (SIZEOF_INT == SIZEOF_ATTR_T)
    return (attr_t) scm_to_uint (x);
  else if (SIZEOF_LONG == SIZEOF_ATTR_T)
    return (attr_t) scm_to_ulong (x);
  else
    abort ();
}

SCM
_scm_from_attr (attr_t x)
{
  if (SIZEOF_INT == SIZEOF_ATTR_T)
    return scm_from_uint (x);
  else if (SIZEOF_LONG == SIZEOF_ATTR_T)
    return scm_from_ulong (x);
  else
    abort ();
}


/*
  CHARACTERS

  xchar: a wide character with possible combining characters and its
  associated renditions.  In C, a cchar_t struct.  In scheme, a list
  where element 0 is the attributes, element 1 is the color pair, and
  the rest of the list is the code points of the character and its
  accents.
*/

int
_scm_is_xchar (SCM x)
{
  int i, len;

  if (!scm_is_true (scm_list_p (x)))
    return 0;

  len = scm_to_int (scm_length (x));

  if (len > 2 + GUCU_CCHARW_MAX
      || !_scm_is_attr (scm_list_ref (x, scm_from_int (0)))
      || !scm_is_integer (scm_list_ref (x, scm_from_int (1))))
    return 0;

  for (i = 2; i < len; i++)
    if (!SCM_CHARP (scm_list_ref (x, scm_from_int (i))))
      return 0;

  return 1;
}

#ifdef HAVE_NCURSESW
/* Converts a wide NCurses complex character structure to a GuCu
   complex character */
SCM
_scm_xchar_from_cchar (cchar_t * x)
{
  int i;
  int len;
  int ret;
  wchar_t wch[10];
  attr_t attr;
  short color_pair;
  SCM element;
  SCM element_list;
  SCM total_list = SCM_EOL;

  assert (x != NULL);

  len = getcchar (x, 0, 0, 0, 0);
  /* Starting from the patch on 2009/07/18, the length returned by
     getcchar includes the trailing NULL.  Prior to that, it did not
     include the trailing NULL. */
  if (NCURSES_VERSION_MAJOR > 5
      || (NCURSES_VERSION_MAJOR == 5 && NCURSES_VERSION_MINOR > 7)
      || (NCURSES_VERSION_MAJOR == 5 && NCURSES_VERSION_MINOR == 7
          && NCURSES_VERSION_PATCH >= 20090718))
    {
      len--;
    }

  ret = getcchar (x, wch, &attr, &color_pair, NULL);

  if (ret == ERR)
    scm_misc_error (NULL, "error unpacking complex char", SCM_EOL);

  /* Strip the color info from attr */
  attr &= A_ATTRIBUTES ^ A_COLOR;

  total_list =
    scm_list_2 (_scm_from_attr (attr), scm_from_short (color_pair));

  for (i = 0; i < len; i++)
    {
#ifdef GUILE_CHARS_ARE_UCS4
      {
        uint32_t cp;
        ret = wchar_to_codepoint (wch[i], &cp);
        if (ret == 0)
          element = SCM_MAKE_CHAR (GUCU_REPLACEMENT_CODEPOINT);
        else
          element = SCM_MAKE_CHAR (cp);
      }
#else
      {
        int b = wctob ((wint_t) wch[i]);
        if (b == EOF)
          element = SCM_MAKE_CHAR (GUCU_REPLACEMENT_CHAR);
        else
          element = SCM_MAKE_CHAR ((unsigned char) b);
      }
#endif
      element_list = scm_list_1 (element);
      total_list = scm_append (scm_list_2 (total_list, element_list));
    }

  return total_list;
}
#endif

/* Converts a Curses rendered character to a GuCu complex character */
SCM
_scm_xchar_from_chtype (chtype x)
{
  unsigned char c;
  attr_t attr;
  short color_pair;
  SCM total_list = SCM_EOL;

  attr = x & (A_ATTRIBUTES ^ A_COLOR);
  color_pair = PAIR_NUMBER (x);
  c = x & A_CHARTEXT;

#ifdef GUILE_CHARS_ARE_UCS4
  {
    int ret;
    uint32_t cp;
    ret = locale_char_to_codepoint (c, &cp);
    if (!ret)
      total_list =
        scm_list_3 (_scm_from_attr (attr), scm_from_short (color_pair),
                    SCM_MAKE_CHAR (GUCU_REPLACEMENT_CODEPOINT));
    else
      total_list =
        scm_list_3 (_scm_from_attr (attr), scm_from_short (color_pair),
                    SCM_MAKE_CHAR (cp));
  }
#else
  total_list = scm_list_3 (_scm_from_attr (attr), scm_from_short (color_pair),
                           SCM_MAKE_CHAR (c));
#endif

  return total_list;

}

/* Converts an 8-bit locale-encoded character to a Guile character */
SCM
_scm_schar_from_char (char c)
{
#ifdef GUILE_CHARS_ARE_UCS4
  int ret;
  uint32_t cp;

  ret = locale_char_to_codepoint (c, &cp);
  if (!ret)
    return SCM_BOOL_F;

  return SCM_MAKE_CHAR (cp);
#else
  return SCM_MAKE_CHAR (c);
#endif
}

/* Converts a libc wide character to a Guile characters */
SCM
_scm_schar_from_wchar (wchar_t ch)
{
#ifdef GUILE_CHARS_ARE_UCS4
  int ret;
  uint32_t cp;

  ret = wchar_to_codepoint (ch, &cp);
  if (ret == 0)
    return SCM_BOOL_F;

  return SCM_MAKE_CHAR (cp);
#else
  int b = wctob ((wint_t) ch);
  if (b == EOF)
    return SCM_BOOL_F;

  return SCM_MAKE_CHAR ((unsigned char) b);
#endif
}

#ifdef HAVE_NCURSESW
/* Converts a GuCu complex character to a wide NCurses complex character */
cchar_t *
_scm_xchar_to_cchar (SCM x)
{
  int i;
  SCM member;
  wchar_t wch[GUCU_CCHARW_MAX + 1];

  cchar_t *cchar = (cchar_t *) scm_malloc (sizeof (cchar_t));
  int len = scm_to_int (scm_length (x));
  attr_t attr = _scm_to_attr (scm_list_ref (x, scm_from_int (0)));
  short color_pair = scm_to_short (scm_list_ref (x, scm_from_int (1)));

  assert (_scm_is_xchar (x));

  for (i = 2; i < len; i++)
    {
      member = scm_list_ref (x, scm_from_int (i));

#ifdef GUILE_CHARS_ARE_UCS4
      {
        int ret;
        uint32_t codepoint;
        wchar_t wc;

        codepoint = SCM_CHAR (member);
        ret = codepoint_to_wchar (codepoint, &wc);
        if (ret)
          {
            wch[i - 2] = wc;
          }
        else
          {
            wch[i - 2] = GUCU_REPLACEMENT_WCHAR;
            wch[i - 1] = L'\0';
            break;
          }
      }
#else
      {
        wint_t wint;
        wint = btowc ((int) SCM_CHAR (member));
        if (wint == WEOF)
          {
            wch[i - 2] = GUCU_REPLACEMENT_WCHAR;
            wch[i - 1] = L'\0';
            break;
          }
        else
          {
            wch[i - 2] = (wchar_t) wint;
          }
      }
#endif
    }
  wch[len - 2] = L'\0';

  if (OK != setcchar (cchar, wch, attr, color_pair, NULL))
    {
      return (cchar_t *) NULL;
    }

  return cchar;
}
#endif

chtype
_scm_xchar_to_chtype (SCM x)
{
  chtype ch;
  attr_t attr;
  short color_pair;
  char c;

#ifdef GUILE_CHARS_ARE_UCS4
  int ret;
  uint32_t codepoint;

  assert (_scm_is_xchar (x));

  codepoint = SCM_CHAR (scm_list_ref (x, scm_from_int (2)));
  ret = codepoint_to_locale_char (codepoint, &c);
  if (ret)
    ch = (chtype) (unsigned char) c;
  else
    ch = (chtype) (unsigned char) GUCU_REPLACEMENT_CHAR;
  attr = _scm_to_attr (scm_list_ref (x, scm_from_int (0)));
  color_pair = scm_to_short (scm_list_ref (x, scm_from_int (1)));
  ch = ch | attr | COLOR_PAIR (color_pair);

#else
  assert (_scm_is_xchar (x));

  c = SCM_CHAR (scm_list_ref (x, scm_from_int (2)));
  attr = _scm_to_attr (scm_list_ref (x, scm_from_int (0)));
  color_pair = scm_to_short (scm_list_ref (x, scm_from_int (1)));
  ch = (chtype) (unsigned char) c | attr | COLOR_PAIR (color_pair);
#endif

  return ch;

}

wchar_t
_scm_schar_to_wchar (SCM x)
{
#ifdef GUILE_CHARS_ARE_UCS4
  int ret;
  wchar_t c;
  uint32_t codepoint;

  assert (SCM_CHARP (x));

  codepoint = SCM_CHAR (x);
  ret = codepoint_to_wchar (codepoint, &c);
  if (!ret)
    return GUCU_REPLACEMENT_WCHAR;

  return c;
#else
  wint_t wc;

  assert (SCM_CHARP (x));
  wc = btowc ((int) SCM_CHAR (x));
  if (wc == WEOF)
    return GUCU_REPLACEMENT_WCHAR;

  return (wchar_t) wc;
#endif
}

char
_scm_schar_to_char (SCM x)
{
#ifdef GUILE_CHARS_ARE_UCS4
  int ret;
  char c;
  uint32_t codepoint;

  assert (SCM_CHARP (x));

  codepoint = SCM_CHAR (x);
  ret = codepoint_to_locale_char (codepoint, &c);
  if (!ret)
    return GUCU_REPLACEMENT_CHAR;

  return c;
#else
  assert (SCM_CHARP (x));
  return SCM_CHAR (x);
#endif
}

SCM
gucu_schar_from_char (SCM c)
{
  int c_c;
  SCM_ASSERT (scm_is_integer (c), c, SCM_ARG1, "%scheme-char-from-c-char");
  c_c = scm_to_int (c);
  return _scm_schar_from_char ((char) (unsigned char) c_c);
}

SCM
gucu_schar_to_char (SCM c)
{
  char c_c;
  SCM_ASSERT (SCM_CHARP (c), c, SCM_ARG1, "%scheme-char-to-c-char");
  c_c = _scm_schar_to_char (c);
  return scm_from_uint ((unsigned char) c_c);
}

SCM
gucu_schar_from_wchar (SCM wc)
{
  wchar_t c_wc;
  SCM_ASSERT (scm_is_integer (wc), wc, SCM_ARG1, "%scheme-char-from-c-wchar");
  c_wc = scm_to_uint (wc);
  return _scm_schar_from_wchar (c_wc);
}

SCM
gucu_schar_to_wchar (SCM c)
{
  wchar_t c_c;
  SCM_ASSERT (SCM_CHARP (c), c, SCM_ARG1, "%scheme-char-to-c-wchar");
  c_c = _scm_schar_to_wchar (c);
  return scm_from_uint (c_c);
}

SCM
gucu_xchar_from_chtype (SCM c)
{
  SCM_ASSERT (_scm_is_chtype (c), c, SCM_ARG1, "%xchar-from-chtype");
  return _scm_xchar_from_chtype (_scm_to_chtype (c));
}

SCM
gucu_xchar_to_chtype (SCM c)
{
  SCM_ASSERT (_scm_is_xchar (c), c, SCM_ARG1, "%xchar-to-chtype");
  return _scm_from_chtype (_scm_xchar_to_chtype (c));
}

///////////////////////////////////
// STRINGS

// Guile strings are either standard strings, a list of chars, or a
// list of cchars

int
_scm_is_xstring (SCM x)
{
  if (scm_is_true (scm_list_p (x)))
    {
      int i, len;

      len = scm_to_int (scm_length (x));
      for (i = 0; i < len; i++)
        {
          if (!_scm_is_xchar (scm_list_ref (x, scm_from_int (i))))
            return 0;
        }
    }
  return 1;
}

#ifdef HAVE_NCURSESW
SCM
_scm_sstring_from_wint_string (const wint_t * x)
{
  int i, len;
  SCM member, xstring;

  assert (x != NULL);

  len = 0;
  while (x[len] != 0)
    len++;
  xstring = SCM_EOL;
  for (i = 0; i < len; i++)
    {
      if (x[i] <= WCHAR_MAX)
        member = _scm_schar_from_wchar (x[i]);
      else
        member = SCM_MAKE_CHAR (GUCU_REPLACEMENT_CODEPOINT);
      xstring = scm_append (scm_list_2 (xstring, scm_list_1 (member)));
    }

  return scm_string (xstring);
}
#endif

#ifdef HAVE_NCURSESW
SCM
_scm_sstring_from_wstring (const wchar_t *x)
{
  size_t i;
  SCM member, xstring;

  assert (x != NULL);

  xstring = SCM_EOL;
  for (i = 0; i < wcslen (x); i++)
    {
      member = _scm_schar_from_wchar (x[i]);
      xstring = scm_append (scm_list_2 (xstring, scm_list_1 (member)));
    }

  return scm_string (xstring);
}
#endif

char *
_scm_sstring_to_locale_string (SCM x)
{
  assert (scm_is_string (x));

  return scm_to_locale_string (x);
}

wchar_t *
_scm_sstring_to_wstring (SCM x)
{
  size_t i, len;
  SCM member;
  wchar_t *wstring;
  wchar_t wchar;

  assert (scm_is_string (x));

  len = scm_c_string_length (x);
  wstring = (wchar_t *) scm_malloc (sizeof (wchar_t) * (len + 1));

  for (i = 0; i < len; i++)
    {
      member = scm_c_string_ref (x, i);
      wchar = _scm_schar_to_wchar (member);
      memcpy (wstring + i, &wchar, sizeof (wchar_t));
    }
  wstring[len] = L'\0';

  return wstring;
}

SCM
_scm_xstring_from_chstring (const chtype *x)
{
  size_t i;
  SCM member, xstring;

  assert (x != NULL);

  xstring = SCM_EOL;
  i = 0;
  while (1)
    {
      if (x[i] == 0)
        break;
      member = _scm_xchar_from_chtype (x[i]);
      xstring = scm_append (scm_list_2 (xstring, scm_list_1 (member)));
      i++;
    }

  return xstring;
}


#ifdef HAVE_NCURSESW
SCM
_scm_xstring_from_cstring (const cchar_t * x)
{
  int i, n;
  SCM member, xstring;
  wchar_t wch[GUCU_CCHARW_MAX];
  attr_t attrs;
  short color_pair;

  assert (x != NULL);

  xstring = SCM_EOL;
  i = 0;
  while (1)
    {
      if (x[i].chars[0] == 0)
        break;
      n = getcchar (&(x[i]), NULL, NULL, NULL, NULL);
      /* Starting from the patch on 2009/07/18, the length returned by
         getcchar includes the trailing NULL.  Prior to that, it did not
         include the trailing NULL. */

      if (NCURSES_VERSION_MAJOR > 5
          || (NCURSES_VERSION_MAJOR == 5 && NCURSES_VERSION_MINOR > 7)
          || (NCURSES_VERSION_MAJOR == 5 && NCURSES_VERSION_MINOR == 7
              && NCURSES_VERSION_PATCH >= 20090718))
        {
          n--;
        }

      if (n == 0)
        break;
      getcchar (&(x[i]), wch, &attrs, &color_pair, NULL);
      if (n == 1)
        member = scm_list_3 (_scm_from_attr (attrs),
                             scm_from_short (color_pair),
                             _scm_schar_from_wchar (wch[0]));

      else if (n == 2)
        member = scm_list_4 (_scm_from_attr (attrs),
                             scm_from_short (color_pair),
                             _scm_schar_from_wchar (wch[0]),
                             _scm_schar_from_wchar (wch[1]));
      else if (n == 3)
        member = scm_list_5 (_scm_from_attr (attrs),
                             scm_from_short (color_pair),
                             _scm_schar_from_wchar (wch[0]),
                             _scm_schar_from_wchar (wch[1]),
                             _scm_schar_from_wchar (wch[2]));
      else if (n == 4)
        member = scm_list_n (_scm_from_attr (attrs),
                             scm_from_short (color_pair),
                             _scm_schar_from_wchar (wch[0]),
                             _scm_schar_from_wchar (wch[1]),
                             _scm_schar_from_wchar (wch[2]),
                             _scm_schar_from_wchar (wch[3]), SCM_UNDEFINED);

      else if (n == 5)
        member = scm_list_n (_scm_from_attr (attrs),
                             scm_from_short (color_pair),
                             _scm_schar_from_wchar (wch[0]),
                             _scm_schar_from_wchar (wch[1]),
                             _scm_schar_from_wchar (wch[2]),
                             _scm_schar_from_wchar (wch[3]),
                             _scm_schar_from_wchar (wch[4]), SCM_UNDEFINED);
      else
        abort ();

      xstring = scm_append (scm_list_2 (xstring, scm_list_1 (member)));
      i++;
    }

  return xstring;
}
#endif

chtype *
_scm_xstring_to_chstring (SCM x)
{
  int i, len;
  SCM member;
  chtype *chstring;
  chtype ch;

  assert (_scm_is_xstring (x));

  len = scm_to_int (scm_length (x));
  chstring = (chtype *) scm_malloc (sizeof (chtype) * (len + 1));

  for (i = 0; i < len; i++)
    {
      member = scm_list_ref (x, scm_from_int (i));
      ch = _scm_xchar_to_chtype (member);
      memcpy (chstring + i, &ch, sizeof (chtype));
    }
  chstring[len] = 0;

  return chstring;
}

#ifdef HAVE_NCURSESW
cchar_t *
_scm_xstring_to_cstring (SCM x)
{
  int i, len;
  SCM member;
  cchar_t *cstring;
  cchar_t *cchar;
  static cchar_t terminator;
  static int first = 1;

  assert (_scm_is_xstring (x));

  if (first)
    {
      wchar_t wch = L'\0';
      setcchar (&terminator, &wch, A_NORMAL, 0, NULL);
      first = 0;
    }

  len = scm_to_int (scm_length (x));
  cstring = (cchar_t *) scm_malloc (sizeof (cchar_t) * (len + 1));

  for (i = 0; i < len; i++)
    {
      member = scm_list_ref (x, scm_from_int (i));
      cchar = _scm_xchar_to_cchar (member);
      memcpy (cstring + i, cchar, sizeof (cchar_t));
      free (cchar);
    }

  memcpy (cstring + len, &terminator, sizeof (cchar_t));

  return cstring;
}

#endif



// chtype -- in C, an integer that contains a characters and its rendition.
// In Scheme, an integer.

int
_scm_is_chtype (SCM x)
{
  return scm_is_integer (x);
}

chtype
_scm_to_chtype (SCM x)
{
  assert (_scm_is_chtype (x));

  if (SIZEOF_INT == SIZEOF_CHTYPE)
    return (chtype) scm_to_uint (x);
  else if (SIZEOF_LONG == SIZEOF_CHTYPE)
    return (chtype) scm_to_ulong (x);
  else
    abort ();
}

SCM
_scm_from_chtype (chtype x)
{
  if (SIZEOF_INT == SIZEOF_CHTYPE)
    return scm_from_uint (x);
  else if (SIZEOF_LONG == SIZEOF_CHTYPE)
    return scm_from_ulong (x);
  else
    abort ();
}

// mevent -- in C, a MEVENT.  In scheme, a list of 5 elements
int
_scm_is_mevent (SCM x)
{
  int err = 0;
  SCM member;
  int i;

  if (scm_is_true (scm_list_p (x)))
    {
      int len = scm_to_int (scm_length (x));

      for (i = 0; i < len; i++)
        {
          member = scm_list_ref (x, scm_from_int (i));
          if (!scm_is_integer (member))
            err++;
        }
    }
  else
    err++;

  if (err > 0)
    return 0;
  else
    return 1;
}

MEVENT *
_scm_to_mevent (SCM x)
{
  MEVENT event;
  MEVENT *me;

  assert (_scm_is_mevent (x));

  /* Convert the members before allocating, because a conversion can
     throw.  */
  event.id = scm_to_short (scm_list_ref (x, scm_from_int (0)));
  event.x = scm_to_int (scm_list_ref (x, scm_from_int (1)));
  event.y = scm_to_int (scm_list_ref (x, scm_from_int (2)));
  event.z = scm_to_int (scm_list_ref (x, scm_from_int (3)));
  event.bstate = scm_to_ulong (scm_list_ref (x, scm_from_int (4)));

  me = (MEVENT *) scm_malloc (sizeof (MEVENT));
  *me = event;

  return (me);
}

SCM
_scm_from_mevent (MEVENT * me)
{
  assert (me != NULL);

  return scm_list_5
    (scm_from_short (me->id),
     scm_from_int (me->x),
     scm_from_int (me->y), scm_from_int (me->z), scm_from_ulong (me->bstate));
}

SCM
gucu_is_mevent_p (SCM x)
{
  return scm_from_bool (_scm_is_mevent (x));
}


/* Deferred freeing of ncurses structures.

   Guile runs the GC free functions of foreign objects, which are
   finalizers, in a separate finalization thread.  ncurses is not
   thread-safe, so calling it from a finalizer can corrupt its state
   while the program is calling ncurses at the same time.  Instead, the
   GC free functions only record what is to be freed, without calling
   ncurses, and the actual freeing is done by an async that runs at a
   safe point in the thread that uses curses, which is the thread that
   called initscr or newterm.

   The deferred functions run outside of any procedure call made by
   the program, so they must not throw.  */

typedef struct pending_free
{
  gucu_free_func func;
  void *a;
  void *b;
  void *c;
  struct pending_free *next;
} pending_free;

static scm_i_pthread_mutex_t pending_lock = SCM_I_PTHREAD_MUTEX_INITIALIZER;
static pending_free *pending_head = NULL;
static pending_free **pending_tail = &pending_head;
static int pending_scheduled = 0;
/* For tests: the number of frees that have been deferred, and the
   number that have been run.  */
static unsigned long pending_queued_count = 0;
static unsigned long pending_run_count = 0;
static SCM pending_proc = SCM_BOOL_F;
static SCM curses_thread = SCM_BOOL_F;

/* Run the pending frees that are in the queue now, in the current
   thread.  If ONLY_IN_CURSES_THREAD, do nothing unless the current
   thread is the curses thread.  */
static void
run_pending_frees (int only_in_curses_thread)
{
  pending_free *p, *next;
  SCM self = scm_current_thread ();

  scm_i_pthread_mutex_lock (&pending_lock);
  if (only_in_curses_thread && !scm_is_eq (self, curses_thread))
    {
      scm_i_pthread_mutex_unlock (&pending_lock);
      return;
    }
  p = pending_head;
  pending_head = NULL;
  pending_tail = &pending_head;
  pending_scheduled = 0;
  scm_i_pthread_mutex_unlock (&pending_lock);

  while (p != NULL)
    {
      next = p->next;
      p->func (p->a, p->b, p->c);
      free (p);
      pending_run_count++;
      p = next;
    }
}

/* Run the pending frees.  This is called as an async in the curses
   thread.  If the curses thread has changed since this async was
   scheduled, the frees have been rescheduled in the new curses
   thread, and must not be run here.  */
static SCM
gucu_run_pending_frees (void)
{
  run_pending_frees (1);
  return SCM_UNSPECIFIED;
}

/* Return a list of the number of frees that have been deferred and the
   number that have been run, so that tests can wait for deferred frees
   to complete.  */
static SCM
gucu_deferred_free_count (void)
{
  unsigned long queued;

  scm_i_pthread_mutex_lock (&pending_lock);
  queued = pending_queued_count;
  scm_i_pthread_mutex_unlock (&pending_lock);

  return scm_list_2 (scm_from_ulong (queued),
                     scm_from_ulong (pending_run_count));
}

/* Arrange for FUNC to be called with A, B and C in the curses thread.
   This may be called from a finalizer in any thread.  */
void
gucu_defer_free (gucu_free_func func, void *a, void *b, void *c)
{
  pending_free *p = malloc (sizeof (pending_free));
  int schedule;
  SCM thread;

  /* Leaking is better than throwing in a finalizer.  */
  if (p == NULL)
    return;

  p->func = func;
  p->a = a;
  p->b = b;
  p->c = c;
  p->next = NULL;

  scm_i_pthread_mutex_lock (&pending_lock);
  *pending_tail = p;
  pending_tail = &p->next;
  pending_queued_count++;
  schedule = !pending_scheduled;
  pending_scheduled = 1;
  thread = curses_thread;
  scm_i_pthread_mutex_unlock (&pending_lock);

  if (schedule)
    scm_system_async_mark_for_thread (pending_proc, thread);
}

/* Set up deferred frees.  This must be called by the initialization
   of every module that defines a type whose GC free function defers
   frees, because a program may use, say, (ncurses form) without
   (ncurses curses).  It also defines %deferred-free-count in the
   current module.  */
void
gucu_init_deferred_free (void)
{
  static int first = 1;

  if (first)
    {
      pending_proc = scm_permanent_object
        (scm_c_make_gsubr ("%run-pending-frees", 0, 0, 0,
                           gucu_run_pending_frees));
      /* Until initscr or newterm is called, deferred frees are run in
         the thread that loaded the library.  */
      curses_thread = scm_gc_protect_object (scm_current_thread ());
      first = 0;
    }

  scm_c_define_gsubr ("%deferred-free-count", 0, 0, 0,
                      gucu_deferred_free_count);
}

/* Make the current thread the thread that uses curses, in which the
   deferred frees are run.  */
void
gucu_set_curses_thread (void)
{
  SCM new = scm_gc_protect_object (scm_current_thread ());
  SCM old;
  int reschedule;

  scm_i_pthread_mutex_lock (&pending_lock);
  old = curses_thread;
  curses_thread = new;
  reschedule = pending_scheduled;
  scm_i_pthread_mutex_unlock (&pending_lock);

  /* Frees that were scheduled in the old curses thread are run in the
     new one instead.  */
  if (reschedule && !scm_is_eq (old, new))
    scm_system_async_mark_for_thread (pending_proc, new);

  scm_gc_unprotect_object (old);
}

/* Screens.

   ncurses's delscreen frees every window of the screen, including the
   windows created by this library, such as by newwin, and the
   screen's own stdscr.  So each <window> and each window owner record
   notes which screen was current when it was made, as a serial number
   that is never reused, and once that screen is deleted, the <window>
   is no longer a window and the WINDOW * is never used again.

   The screen made by initscr is recorded with a NULL SCREEN *, since
   ncurses doesn't return it.  It can't be deleted from Scheme.  Serial
   number 0 is used before any screen is made, and is never deleted.  */

typedef struct screen_record
{
  SCREEN *screen;
  unsigned long serial;
  struct screen_record *next;
} screen_record;

/* The list of screen records is changed only in the curses thread,
   but it is read by finalizers, so it is protected by a lock.  */
static scm_i_pthread_mutex_t screen_lock = SCM_I_PTHREAD_MUTEX_INITIALIZER;
static screen_record *screen_records = NULL;
static unsigned long next_screen_serial = 1;
static unsigned long current_screen_serial = 0;

static void window_owners_forget_screen (unsigned long serial);

/* Find the record of SCREEN.  The caller holds screen_lock.  */
static screen_record *
screen_record_find (SCREEN *screen)
{
  screen_record *rec;

  for (rec = screen_records; rec != NULL; rec = rec->next)
    {
      if (rec->screen == screen)
        return rec;
    }

  return NULL;
}

/* Return true if the screen with serial number SERIAL has not been
   deleted.  The caller holds screen_lock.  */
static int
screen_serial_live_locked (unsigned long serial)
{
  screen_record *rec;

  if (serial == 0)
    return 1;
  for (rec = screen_records; rec != NULL; rec = rec->next)
    {
      if (rec->serial == serial)
        return 1;
    }

  return 0;
}

/* Return true if the screen with serial number SERIAL has not been
   deleted.  */
static int
screen_serial_live (unsigned long serial)
{
  int live;

  scm_i_pthread_mutex_lock (&screen_lock);
  live = screen_serial_live_locked (serial);
  scm_i_pthread_mutex_unlock (&screen_lock);

  return live;
}

/* Record SCREEN, which was just made by initscr or newterm and is now
   the current screen.  For initscr, SCREEN is NULL.  */
void
gucu_screen_created (SCREEN *screen)
{
  screen_record *rec = scm_malloc (sizeof (*rec));

  scm_i_pthread_mutex_lock (&screen_lock);
  rec->screen = screen;
  rec->serial = next_screen_serial++;
  rec->next = screen_records;
  screen_records = rec;
  current_screen_serial = rec->serial;
  scm_i_pthread_mutex_unlock (&screen_lock);
}

/* Note that set_term has made SCREEN the current screen.  */
void
gucu_screen_selected (SCREEN *screen)
{
  screen_record *rec;

  scm_i_pthread_mutex_lock (&screen_lock);
  rec = screen_record_find (screen);
  if (rec != NULL)
    current_screen_serial = rec->serial;
  scm_i_pthread_mutex_unlock (&screen_lock);
}

/* Panels.

   The panels made by make-panel! are recorded with the screen of
   their window, so that delscreen can delete them.  ncurses keeps a
   stack of the panels of each screen, but a hidden panel is not in
   it, so it can't be found there.  The records are only used in the
   thread that uses curses.  */

typedef struct panel_record
{
  PANEL *panel;
  /* The serial number of the screen of the panel's window.  */
  unsigned long screen;
  struct panel_record *next;
} panel_record;

static panel_record *panel_records = NULL;

static unsigned long window_screen_serial (SCM x);

/* Record PANEL, which make-panel! just made for the <window> WIN.  */
void
gucu_panel_created (SCM win, PANEL *panel)
{
  panel_record *rec = scm_malloc (sizeof (*rec));

  rec->panel = panel;
  rec->screen = window_screen_serial (win);
  rec->next = panel_records;
  panel_records = rec;
}

/* Delete PANEL and its record.  Return the result of del_panel.  */
int
gucu_panel_delete (PANEL *panel)
{
  panel_record **pp;
  int ret;

  set_panel_userptr (panel, NULL);
  ret = del_panel (panel);
  if (ret == ERR)
    return ret;

  for (pp = &panel_records; *pp != NULL; pp = &(*pp)->next)
    {
      if ((*pp)->panel == panel)
        {
          panel_record *rec = *pp;
          *pp = rec->next;
          free (rec);
          break;
        }
    }

  return ret;
}

/* Return the number of panels that have not been deleted, for
   tests.  */
SCM
gucu_panel_count (void)
{
  panel_record *rec;
  unsigned long n = 0;

  for (rec = panel_records; rec != NULL; rec = rec->next)
    n++;

  return scm_from_ulong (n);
}

/* Delete the panels of the screen with serial number SERIAL, hidden or
   not.  */
static void
screen_delete_panels (unsigned long serial)
{
  panel_record **pp = &panel_records;

  while (*pp != NULL)
    {
      panel_record *rec = *pp;
      if (rec->screen == serial)
        {
          set_panel_userptr (rec->panel, NULL);
          del_panel (rec->panel);
          *pp = rec->next;
          free (rec);
        }
      else
        pp = &rec->next;
    }
}

/* Prepare for SCREEN to be deleted: free what is still waiting to be
   freed while its windows are valid, delete its panels, and forget its
   windows, which delscreen will free.  */
static void
screen_forget (SCREEN *screen)
{
  screen_record *rec = NULL;
  screen_record **pp;

  if (screen == NULL)
    return;

  /* This runs in the thread that is using curses.  */
  run_pending_frees (0);

  /* Once the record is removed, the windows of the screen are no
     longer windows, and finalizers leave their panels alone.  */
  scm_i_pthread_mutex_lock (&screen_lock);
  for (pp = &screen_records; *pp != NULL; pp = &(*pp)->next)
    {
      if ((*pp)->screen == screen)
        {
          rec = *pp;
          *pp = rec->next;
          break;
        }
    }
  scm_i_pthread_mutex_unlock (&screen_lock);

  if (rec == NULL)
    return;

  screen_delete_panels (rec->serial);
  window_owners_forget_screen (rec->serial);
  free (rec);
}

// screen -- in C, a SCREEN * and the associated input and output FILE
// * used to open it.  In Scheme, a pointer to a structure containing
// the same.

// The ncurses SCREEN type depends on file descriptors for input and
// output.  To make sure these file descriptors aren't closed or
// garbage collected prematurely, we carry references to them along
// with the SCREEN structure.  They must all exist as a set.

int
_scm_is_screen (SCM x)
{
  if (SCM_IS_A_P (x, screen_fo_type))
    {
      if (scm_foreign_object_ref (x, 0) != NULL)
        return 1;
      else
        return 0;
    }
  else
    return 0;
}

SCREEN *
_scm_to_screen (SCM x)
{
  assert (_scm_is_screen (x));
  return scm_foreign_object_ref (x, 0);
}

void
_scm_to_screen_and_ports (SCM x, SCREEN **screen, FILE **ifp, FILE **ofp)
{
  assert (_scm_is_screen (x));
  assert (screen != NULL);
  assert (ifp != NULL);
  assert (ofp != NULL);
  *screen = scm_foreign_object_ref (x, 0);
  *ifp = scm_foreign_object_ref (x, 1);
  *ofp = scm_foreign_object_ref (x, 2);
}

SCM
_scm_from_screen_and_ports (SCREEN *x, FILE *ifp, FILE *ofp)
{
  SCM s_screen;

  assert (x != NULL);
  assert (ifp != NULL);
  assert (ofp != NULL);

  s_screen = scm_make_foreign_object_3 (screen_fo_type, x, ifp, ofp);
  return s_screen;
}

/*  The GC free procedure doesn't check the type, because in GC free
 *  procedures, the foreign object may have already forgotten its
 *  type. */
static void
screen_free_now (void *screen, void *ifp, void *ofp)
{
  if (screen != NULL)
    {
      screen_forget ((SCREEN *) screen);
      delscreen ((SCREEN *) screen);
    }
  if (ifp != NULL)
    fclose ((FILE *) ifp);
  if (ofp != NULL)
    fclose ((FILE *) ofp);
}

/* Detach the screen and its files from the foreign object X, and
   return them.  */
static void
screen_detach (SCM x, SCREEN **screen, FILE **ifp, FILE **ofp)
{
  *screen = scm_foreign_object_ref (x, 0);
  *ifp = scm_foreign_object_ref (x, 1);
  *ofp = scm_foreign_object_ref (x, 2);
  scm_foreign_object_set_x (x, 0, NULL);
  scm_foreign_object_set_x (x, 1, NULL);
  scm_foreign_object_set_x (x, 2, NULL);
}

static void
gc_free_screen (SCM x)
{
  SCREEN *screen;
  FILE *ifp, *ofp;

  screen_detach (x, &screen, &ifp, &ofp);
  if (screen != NULL || ifp != NULL || ofp != NULL)
    gucu_defer_free (screen_free_now, screen, ifp, ofp);
}

void
_scm_free_screen (SCM x)
{
  SCREEN *screen;
  FILE *ifp, *ofp;

  assert (_scm_is_screen (x));
  screen_detach (x, &screen, &ifp, &ofp);
  screen_free_now (screen, ifp, ofp);
}

SCM
gucu_is_screen_p (SCM x)
{
  return scm_from_bool (_scm_is_screen (x));
}

SCM
gucu_screen_equalp (SCM x, SCM y)
{
  return scm_from_bool (_scm_to_screen (x) == _scm_to_screen (y));
}

// window -- in C, a WINDOW *.  In Scheme, a foreign
// object that contains the pointer

/* Windows created by this library are recorded in a list of window
   owners, which is kept outside of the garbage-collected heap.  An
   ncurses window may be used by other ncurses structures that hold
   its WINDOW *: a subwindow uses its parent window, and a form or
   menu uses its window and subwindow.  The users of a
   window are counted here, and the WINDOW * is only freed once its
   Scheme foreign object is gone and it has no remaining users.

   This can't be done with references between the Scheme objects
   alone, because Guile does not order finalizers: when a window and
   its subwindow become unreachable at the same time, either one can be
   finalized first.  Since the owner record is not part of either
   Scheme object, it stays valid whatever the order.

   Windows that this library did not create, such as stdscr and
   curscr, are not recorded and are never freed.  ncurses owns them,
   and they may be wrapped by more than one Scheme object.

   Forms, menus and subwindows refer to the owner record of their
   window, not to its WINDOW *.  When delscreen frees a window that a
   form or menu still uses, its record is removed from the list, so
   that a new window allocated at the same address gets a record of its
   own, but it is kept, marked as freed, until its last user releases
   it.  */

struct window_owner
{
  WINDOW *win;
  /* For a subwindow, the owner record of the parent window, which this
     window uses.  */
  window_owner *parent;
  /* The number of subwindows, forms and menus that use this window.  */
  int users;
  /* True once the Scheme object for this window is gone.  */
  int handle_gone;
  /* True once delscreen has freed this window.  */
  int freed;
  /* The serial number of the screen of this window.  */
  unsigned long screen;
  struct window_owner *next;
};

static window_owner *window_owners;

static window_owner *
window_owner_find (WINDOW *win)
{
  window_owner *owner;
  for (owner = window_owners; owner != NULL; owner = owner->next)
    {
      if (owner->win == win)
        return owner;
    }

  return NULL;
}

static void
window_owner_unregister (WINDOW *win)
{
  window_owner **pp;

  for (pp = &window_owners; *pp != NULL; pp = &(*pp)->next)
    {
      if ((*pp)->win == win)
        {
          window_owner *owner = *pp;
          *pp = owner->next;
          free (owner);
          return;
        }
    }
}

/* Record a window that was created by this library.  PARENT is the
   window that WIN is a subwindow of, or NULL.  SCREEN is the serial
   number of the screen of WIN.  */
static void
window_register (WINDOW *win, WINDOW *parent, unsigned long screen)
{
  window_owner *parent_owner = NULL;
  window_owner *owner;

  if (parent != NULL)
    parent_owner = window_owner_find (parent);

  owner = window_owner_find (win);
  if (owner == NULL)
    {
      owner = scm_malloc (sizeof (*owner));
      owner->next = window_owners;
      window_owners = owner;
    }
  owner->win = win;
  owner->users = 0;
  owner->handle_gone = 0;
  owner->freed = 0;
  owner->screen = screen;

  /* A parent that this library did not create, such as stdscr, is
     never freed, so there is no need to count its users.  */
  owner->parent = parent_owner;
  if (parent_owner != NULL)
    parent_owner->users++;
}

/* Free the WINDOW * of OWNER and release its parent.  */
static void
window_destroy (window_owner *owner)
{
  WINDOW *win = owner->win;
  window_owner *parent = owner->parent;

  /* delwin only fails if WIN still has subwindows that are not
     recorded here.  Keep the record in that case: leaking the window
     is better than leaving its subwindows with a dangling parent.  */
  if (delwin (win) == ERR)
    return;

  window_owner_unregister (win);
  if (parent != NULL)
    window_release (parent);
}

/* Add one user of WIN, and return its owner record, which the user
   passes to window_release.  A form or menu that holds WIN as its
   window or subwindow is a user of WIN.  Windows not created by this
   library are never freed, so their users are not counted, and NULL
   is returned for them.  */
window_owner *
window_retain (WINDOW *win)
{
  window_owner *owner;

  if (win == NULL)
    return NULL;
  owner = window_owner_find (win);
  if (owner != NULL)
    owner->users++;
  return owner;
}

/* Remove one user of the window of OWNER, and free the window if that
   was its last user and its Scheme object is gone.  */
void
window_release (window_owner *owner)
{
  if (owner == NULL || owner->users <= 0)
    return;

  owner->users--;
  if (owner->users > 0)
    return;
  if (owner->freed)
    /* delscreen has freed the window, and removed the record from the
       list.  */
    free (owner);
  else if (owner->handle_gone)
    window_destroy (owner);
}

/* Return true if delscreen has freed the window of OWNER.  */
int
window_freed (window_owner *owner)
{
  return owner != NULL && owner->freed;
}

/* Forget the windows of the screen with serial number SERIAL, which
   is about to be deleted.  delscreen frees them.  */
static void
window_owners_forget_screen (unsigned long serial)
{
  window_owner *owner;
  window_owner **pp;

  /* A subwindow is on the same screen as its parent, so their records
     go together, and the subwindows are no longer users of their
     parents.  */
  for (owner = window_owners; owner != NULL; owner = owner->next)
    {
      if (owner->screen == serial && owner->parent != NULL)
        {
          owner->parent->users--;
          owner->parent = NULL;
        }
    }

  /* The records of windows still used by forms and menus are kept
     until they are released.  */
  pp = &window_owners;
  while (*pp != NULL)
    {
      owner = *pp;
      if (owner->screen == serial)
        {
          *pp = owner->next;
          owner->next = NULL;
          owner->win = NULL;
          owner->freed = 1;
          if (owner->users <= 0)
            free (owner);
        }
      else
        pp = &owner->next;
    }
}

/* The serial number of the screen of the <window> X.  */
static unsigned long
window_screen_serial (SCM x)
{
  return (unsigned long) scm_foreign_object_unsigned_ref (x, 4);
}

int
_scm_is_window (SCM x)
{
  if (SCM_IS_A_P (x, window_fo_type))
    {
      /* A window is gone once delwin is called on it, or its screen is
         deleted.  */
      if (scm_foreign_object_ref (x, 0) != NULL
          && screen_serial_live (window_screen_serial (x)))
        return 1;
      else
        return 0;
    }
  else
    return 0;

}

WINDOW *
_scm_to_window (SCM x)
{
  assert (_scm_is_window (x));

  return scm_foreign_object_ref (x, 0);
}

/* The serial number of the screen of a window made from the <window>
   ORIG, such as a subwindow or a duplicate: ncurses puts it on the
   screen of ORIG.  If ORIG is #f, it is the current screen.  */
static unsigned long
window_screen_serial_from (SCM orig)
{
  if (scm_is_false (orig))
    return current_screen_serial;
  return window_screen_serial (orig);
}

/* Make a <window> for WIN, which is on the screen with serial number
   SCREEN.  */
static SCM
window_make (SCM parent, SCM name, WINDOW *win, unsigned long screen)
{
  SCM s_win;

  assert (win != NULL);
  assert (_scm_is_window (parent) || scm_is_false (parent));
  assert (scm_is_string (name) || scm_is_false (name));
  void *vals[5] = { win, NULL, SCM_UNPACK_POINTER (parent),
    SCM_UNPACK_POINTER (name), (void *) (uintptr_t) screen
  };

  s_win = scm_make_foreign_object_n (window_fo_type, 5, vals);

  if (0)
    {
#ifdef NCURSES_OPAQUE
      fprintf (stderr, "Making foreign object from window\n");
#else
      fprintf (stderr, "Making foreign object from window at %d, %d\n",
               x->_begx, x->_begy);
#endif
    }

  return (s_win);
}

SCM
_scm_from_window_full (SCM parent, SCM name, WINDOW *win)
{
  return window_make (parent, name, win, window_screen_serial_from (parent));
}

SCM
_scm_from_window (WINDOW *x)
{
  return _scm_from_window_full (SCM_BOOL_F, SCM_BOOL_F, x);
}

/* Make a foreign object for a window that was just created by this
   library, such as by newwin or derwin, and which is freed when it is
   no longer used.  PARENT is the <window> that WIN is a subwindow of,
   or #f.  */
SCM
_scm_from_new_window_full (SCM parent, SCM name, WINDOW *win)
{
  unsigned long screen = window_screen_serial_from (parent);

  assert (win != NULL);

  if (scm_is_false (parent))
    window_register (win, NULL, screen);
  else
    window_register (win, _scm_to_window (parent), screen);

  return window_make (parent, name, win, screen);
}

/* Likewise, for a window that is not a subwindow but was made from the
   <window> ORIG, such as by dupwin, and so is on the screen of ORIG.  */
SCM
_scm_from_new_window_like (SCM orig, WINDOW *win)
{
  unsigned long screen = window_screen_serial_from (orig);

  assert (win != NULL);

  window_register (win, NULL, screen);
  return window_make (SCM_BOOL_F, SCM_BOOL_F, win, screen);
}

SCM
_scm_from_new_window (WINDOW *win)
{
  return _scm_from_new_window_full (SCM_BOOL_F, SCM_BOOL_F, win);
}

// Windows are equal if they point to the same C structures
static SCM
gucu_window_equalp (SCM x1, SCM x2)
{
  WINDOW *win1, *win2;

  SCM_ASSERT (_scm_is_window (x1), x1, SCM_ARG1, "window=?");
  SCM_ASSERT (_scm_is_window (x2), x1, SCM_ARG2, "window=?");

  win1 = _scm_to_window (x1);
  win2 = _scm_to_window (x2);

  if ((win1 == NULL) || (win2 == NULL))
    return SCM_BOOL_F;
  else if (win1 != win2)
    return SCM_BOOL_F;
  else
    return SCM_BOOL_T;
}

/* Free the panel of a window, then free the window, unless it is
   still used by a subwindow, form or menu, in which case it is freed
   when its last user releases it.  Windows not created by this
   library, such as stdscr and curscr, belong to ncurses and are never
   freed.  VSERIAL is the serial number of the screen of the window.  */
static void
window_free_now (void *vwin, void *vpanel, void *vserial)
{
  WINDOW *win = vwin;
  PANEL *panel = vpanel;
  window_owner *owner;

  /* If the screen of the window has been deleted, the window and its
     panel are already gone.  */
  if (!screen_serial_live ((unsigned long) (uintptr_t) vserial))
    return;

  if (panel != NULL)
    gucu_panel_delete (panel);

  owner = window_owner_find (win);
  if (owner != NULL)
    {
      owner->handle_gone = 1;
      if (owner->users == 0)
        window_destroy (owner);
    }
}

static void
gc_free_window (SCM x)
{
  WINDOW *win = scm_foreign_object_ref (x, 0);
  /* Windows should already be null if delwin has been called on them */
  if (win != NULL)
    {
      PANEL *panel = scm_foreign_object_ref (x, 1);
      unsigned long serial = window_screen_serial (x);

      /* %panels-list finds the <window> of a panel through its user
         pointer, and this <window> is going away.  Setting the user
         pointer touches no ncurses state outside of the panel.  The
         lock keeps delscreen from deleting the panel meanwhile.  */
      if (panel != NULL)
        {
          scm_i_pthread_mutex_lock (&screen_lock);
          if (screen_serial_live_locked (serial))
            set_panel_userptr (panel, NULL);
          scm_i_pthread_mutex_unlock (&screen_lock);
        }

      scm_foreign_object_set_x (x, 0, NULL);
      scm_foreign_object_set_x (x, 1, NULL);
      scm_foreign_object_set_x (x, 2, SCM_UNPACK_POINTER (SCM_BOOL_F));
      scm_foreign_object_set_x (x, 3, SCM_UNPACK_POINTER (SCM_BOOL_F));

      gucu_defer_free (window_free_now, win, panel,
                       (void *) (uintptr_t) serial);
    }
}

/* Free a window on request.  Return 0, and do nothing, if the window
   is still used by a subwindow, form or menu, and 1 otherwise.  */
int
free_window (SCM x)
{
  assert (SCM_IS_A_P (x, window_fo_type));

  WINDOW *win = scm_foreign_object_ref (x, 0);
  if (win == NULL)
    return 1;

  window_owner *owner = window_owner_find (win);
  if (owner != NULL && owner->users > 0)
    return 0;

  PANEL *panel = scm_foreign_object_ref (x, 1);
  scm_foreign_object_set_x (x, 1, NULL);
  scm_foreign_object_set_x (x, 2, SCM_UNPACK_POINTER (SCM_BOOL_F));
  scm_foreign_object_set_x (x, 3, SCM_UNPACK_POINTER (SCM_BOOL_F));

  /* A window not created by this library, such as stdscr, is never
     freed, so its foreign object stays usable.  */
  if (owner != NULL)
    scm_foreign_object_set_x (x, 0, NULL);

  window_free_now (win, panel, (void *) (uintptr_t) window_screen_serial (x));
  return 1;
}

SCM
gucu_is_window_p (SCM x)
{
  return scm_from_bool (_scm_is_window (x));
}

#define u8sym(x) scm_from_utf8_symbol(x)
#define makeFO(a,b,c) scm_make_foreign_object_type((a),(b),(c))
void
gucu_init_type ()
{
  static int first = 1;

  if (first)
    {
      gucu_init_deferred_free ();

      scm_c_define_gsubr ("mevent?", 1, 0, 0, gucu_is_mevent_p);

      screen_fo_type = makeFO (u8sym ("screen"),
                               scm_list_3 (u8sym ("screen"),
                                           u8sym ("ifp"),
                                           u8sym ("ofp")), gc_free_screen);
      scm_c_define_gsubr ("screen?", 1, 0, 0, gucu_is_screen_p);
      scm_c_define_gsubr ("screen=?", 2, 0, 0, gucu_screen_equalp);

      /* The window foreign object has 4 slots.
         1. The ncurses WINDOW * structure for this window, or NULL if
         the window has been freed.
         2. The PANEL * if this window has been turned into a PANEL,
         or NULL otherwise.
         3. The SCM parent <window> of a subwin or derwin, or SCM_BOOL_F if
         there is no parent.
         4. The name of the window for debugging purposes, or SCM_BOOL_F
         if there is no name. */
      window_fo_type = makeFO (u8sym ("window"),
                               scm_list_5 (u8sym ("window"),
                                           u8sym ("panel"),
                                           u8sym ("parent"),
                                           u8sym ("name"),
                                           u8sym ("screen")),
                               gc_free_window);
      scm_c_define_gsubr ("window?", 1, 0, 0, gucu_is_window_p);
      scm_c_define_gsubr ("window=?", 2, 0, 0, gucu_window_equalp);

      scm_c_define_gsubr ("%scheme-char-to-c-char", 1, 0, 0,
                          gucu_schar_to_char);
      scm_c_define_gsubr ("%scheme-char-to-c-wchar", 1, 0, 0,
                          gucu_schar_to_wchar);
      scm_c_define_gsubr ("%scheme-char-from-c-char", 1, 0, 0,
                          gucu_schar_from_char);
      scm_c_define_gsubr ("%scheme-char-from-c-wchar", 1, 0, 0,
                          gucu_schar_from_wchar);
      scm_c_define_gsubr ("%xchar-from-chtype", 1, 0, 0,
                          gucu_xchar_from_chtype);
      scm_c_define_gsubr ("%xchar-to-chtype", 1, 0, 0, gucu_xchar_to_chtype);

      first = 0;
    }
}
