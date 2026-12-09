/*
  type.h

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

#ifndef TYPE_H
#define TYPE_H 1

#include <config.h>

#include <libguile.h>
#include <stddef.h>
#include <stdio.h>
#include <wchar.h>

#if HAVE_CURSES_H
#include <curses.h>
#elif HAVE_NCURSES_CURSES_H
#include <ncurses/curses.h>
#elif HAVE_NCURSESW_CURSES_H
#include <ncursesw/curses.h>
#else
#error "No curses.h file included"
#endif

#if HAVE_CURSES_H
#include <panel.h>
#elif HAVE_NCURSES_CURSES_H
#include <ncurses/panel.h>
#elif HAVE_NCURSESW_CURSES_H
#include <ncursesw/panel.h>
#else
#error "No panel.h file included"
#endif


#include "visibility.h"

/*****************************************************************************/
/* CHARACTERS                                                                */

#define GUCU_REPLACEMENT_CHAR ('?')
#define GUCU_REPLACEMENT_CODEPOINT (0xFFFD)
#ifdef __STDC_ISO_10646__
#define GUCU_REPLACEMENT_WCHAR (0xFFFD)
#else
/* This value may be incorrect */
#define GUCU_REPLACEMENT_WCHAR (0xFFFD)
#endif

#define GUCU_PRIVATE_USE_START (0xE000)

GUCU_LOCAL int _scm_is_xchar (SCM x);

#ifdef HAVE_NCURSESW
GUCU_LOCAL cchar_t *_scm_xchar_to_cchar (SCM x);
#endif
GUCU_LOCAL char _scm_schar_to_char (SCM x);
GUCU_LOCAL chtype _scm_xchar_to_chtype (SCM x);
GUCU_LOCAL wchar_t _scm_schar_to_wchar (SCM x);

GUCU_LOCAL SCM _scm_schar_from_char (char c);
GUCU_LOCAL SCM _scm_schar_from_wchar (wchar_t ch);
#ifdef HAVE_NCURSESW
GUCU_LOCAL SCM _scm_xchar_from_cchar (cchar_t * x);
#endif
GUCU_LOCAL SCM _scm_xchar_from_chtype (chtype x);

GUCU_LOCAL SCM gucu_schar_from_char (SCM c);
GUCU_LOCAL SCM gucu_schar_from_wchar (SCM c);
GUCU_LOCAL SCM gucu_schar_to_char (SCM c);
GUCU_LOCAL SCM gucu_schar_to_wchar (SCM c);
GUCU_LOCAL SCM gucu_xchar_from_chtype (SCM c);
GUCU_LOCAL SCM gucu_xchar_to_chtype (SCM c);


/*****************************************************************************/
/* STRINGS                                                                   */

GUCU_LOCAL int _scm_is_xstring (SCM x);

#ifdef HAVE_NCURSESW
GUCU_LOCAL SCM _scm_sstring_from_wint_string (const wint_t * x);
GUCU_LOCAL SCM _scm_sstring_from_wstring (const wchar_t *x);
#endif
GUCU_LOCAL char *_scm_sstring_to_locale_string (SCM x);
GUCU_LOCAL wchar_t *_scm_sstring_to_wstring (SCM x);
GUCU_LOCAL SCM _scm_xstring_from_chstring (const chtype *x);
#ifdef HAVE_NCURSESW
GUCU_LOCAL SCM _scm_xstring_from_cstring (const cchar_t * x);
#endif
GUCU_LOCAL chtype *_scm_xstring_to_chstring (SCM x);
#ifdef HAVE_NCURSESW
GUCU_LOCAL cchar_t *_scm_xstring_to_cstring (SCM x);
#endif

/*****************************************************************************/

GUCU_LOCAL int _scm_is_attr (SCM x);
GUCU_LOCAL attr_t _scm_to_attr (SCM x);
GUCU_LOCAL SCM _scm_from_attr (attr_t x);

GUCU_LOCAL int _scm_is_chtype (SCM x);
GUCU_LOCAL chtype _scm_to_chtype (SCM x);
GUCU_LOCAL SCM _scm_from_chtype (chtype x);

GUCU_LOCAL int _scm_is_chstring (SCM x);
GUCU_LOCAL chtype *_scm_to_chstring (SCM x);
GUCU_LOCAL SCM _scm_from_chstring (chtype *x);

GUCU_LOCAL int _scm_is_file (SCM x);
GUCU_LOCAL FILE *_scm_to_file (SCM x);
GUCU_LOCAL SCM _scm_from_file (FILE *x);

GUCU_LOCAL int _scm_is_mevent (SCM x);
GUCU_LOCAL MEVENT *_scm_to_mevent (SCM x);
GUCU_LOCAL SCM _scm_from_mevent (MEVENT *);

GUCU_LOCAL SCM gucu_is_mevent_p (SCM x);

GUCU_LOCAL int _scm_is_screen (SCM x);
GUCU_LOCAL SCREEN *_scm_to_screen (SCM x);
GUCU_LOCAL SCM _scm_from_screen_and_ports (SCREEN *x, FILE *ifp, FILE *ofp);
GUCU_LOCAL void _scm_to_screen_and_ports (SCM x, SCREEN **screen,
                                          FILE **ifp, FILE **ofp);
GUCU_LOCAL void _scm_free_screen (SCM x);

GUCU_LOCAL SCM gucu_is_screen_p (SCM x);

extern SCM window_fo_type;

/* A function that frees ncurses structures, called with the pointers
   given to gucu_defer_free.  */
typedef void (*gucu_free_func) (void *a, void *b, void *c);

GUCU_LOCAL void gucu_defer_free (gucu_free_func func, void *a, void *b,
                                 void *c);
GUCU_LOCAL void gucu_init_deferred_free (void);
GUCU_LOCAL void gucu_set_curses_thread (void);
GUCU_LOCAL void gucu_screen_created (SCREEN *screen);
GUCU_LOCAL void gucu_screen_selected (SCREEN *screen);
GUCU_LOCAL unsigned long gucu_current_screen_serial (void);
GUCU_LOCAL int gucu_screen_serial_live (unsigned long serial);
GUCU_LOCAL void gucu_panel_created (SCM win, PANEL *panel);
GUCU_LOCAL int gucu_panel_delete (PANEL *panel);
GUCU_LOCAL SCM gucu_panel_count (void);

GUCU_LOCAL int free_window (SCM x);
/* The record of a window created by this library, which counts the
   forms, menus and subwindows that use it.  */
typedef struct window_owner window_owner;
GUCU_LOCAL window_owner *window_retain (WINDOW *win);
GUCU_LOCAL void window_release (window_owner *owner);
GUCU_LOCAL int window_freed (window_owner *owner);

GUCU_LOCAL int _scm_is_window (SCM x);
GUCU_LOCAL WINDOW *_scm_to_window (SCM x);
GUCU_LOCAL SCM _scm_from_window (WINDOW *x);
GUCU_LOCAL SCM _scm_from_window_full (SCM parent, SCM name, WINDOW *win);
GUCU_LOCAL SCM _scm_from_new_window (WINDOW *x);
GUCU_LOCAL SCM _scm_from_new_window_like (SCM orig, WINDOW *win);
GUCU_LOCAL SCM _scm_from_new_window_full (SCM parent, SCM name,
                                         WINDOW *win);

GUCU_LOCAL SCM gucu_is_window_p (SCM x);

GUCU_LOCAL void gucu_init_type (void);

#endif /* not TYPE_H */
