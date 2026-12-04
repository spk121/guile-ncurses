/*
curs_spec.h

Copyright 2009, 2010, 2011, 2016 Free Software Foundation, Inc.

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

#ifndef CURS_SPEC_H
#define CURS_SPEC_H

#include <libguile.h>
#include "visibility.h"

GUCU_LOCAL SCM gucu_color_content (SCM s_color);
GUCU_LOCAL SCM gucu_delwin (SCM win);
GUCU_LOCAL SCM gucu_getbegyx (SCM win);
GUCU_LOCAL SCM gucu_getmaxyx (SCM win);
GUCU_LOCAL SCM gucu_getmouse (void);
GUCU_LOCAL SCM gucu_getparyx (SCM win);
GUCU_LOCAL SCM gucu_getparent (SCM win);
GUCU_LOCAL SCM gucu_getscrreg (SCM win);
GUCU_LOCAL SCM gucu_getsyx (void);
GUCU_LOCAL SCM gucu_getyx (SCM win);
GUCU_LOCAL SCM gucu_innwstr (SCM n);
GUCU_LOCAL SCM gucu_mcprint (SCM data);
GUCU_LOCAL SCM gucu_mousemask (SCM x);
GUCU_LOCAL SCM gucu_mvinnwstr (SCM y, SCM x, SCM n);
GUCU_LOCAL SCM gucu_pair_content (SCM s_color);
GUCU_LOCAL SCM gucu_setupterm (SCM term);
GUCU_LOCAL SCM gucu_tiget (SCM id);
GUCU_LOCAL SCM gucu_ungetmouse (SCM event);
GUCU_LOCAL SCM gucu_wattr_get (SCM win);
GUCU_LOCAL SCM gucu_wattr_set_x (SCM win, SCM attrs, SCM pair);
GUCU_LOCAL SCM gucu_wgetnstr (SCM win, SCM n);
GUCU_LOCAL SCM gucu_winchnstr (SCM win, SCM n);
GUCU_LOCAL SCM gucu_winnstr (SCM win, SCM n);
GUCU_LOCAL SCM gucu_wmouse_trafo (SCM win, SCM y, SCM x, SCM to);

GUCU_LOCAL SCM gucu_ACS_BLOCK (void);
GUCU_LOCAL SCM gucu_ACS_BOARD (void);
GUCU_LOCAL SCM gucu_ACS_BTEE (void);
GUCU_LOCAL SCM gucu_ACS_BULLET (void);
GUCU_LOCAL SCM gucu_ACS_CKBOARD (void);
GUCU_LOCAL SCM gucu_ACS_DARROW (void);
GUCU_LOCAL SCM gucu_ACS_DEGREE (void);
GUCU_LOCAL SCM gucu_ACS_DIAMOND (void);
GUCU_LOCAL SCM gucu_ACS_GEQUAL (void);
GUCU_LOCAL SCM gucu_ACS_HLINE (void);
GUCU_LOCAL SCM gucu_ACS_LANTERN (void);
GUCU_LOCAL SCM gucu_ACS_LARROW (void);
GUCU_LOCAL SCM gucu_ACS_LEQUAL (void);
GUCU_LOCAL SCM gucu_ACS_LLCORNER (void);
GUCU_LOCAL SCM gucu_ACS_LRCORNER (void);
GUCU_LOCAL SCM gucu_ACS_LTEE (void);
GUCU_LOCAL SCM gucu_ACS_NEQUAL (void);
GUCU_LOCAL SCM gucu_ACS_PI (void);
GUCU_LOCAL SCM gucu_ACS_PLMINUS (void);
GUCU_LOCAL SCM gucu_ACS_PLUS (void);
GUCU_LOCAL SCM gucu_ACS_RARROW (void);
GUCU_LOCAL SCM gucu_ACS_RTEE (void);
GUCU_LOCAL SCM gucu_ACS_S1 (void);
GUCU_LOCAL SCM gucu_ACS_S3 (void);
GUCU_LOCAL SCM gucu_ACS_S7 (void);
GUCU_LOCAL SCM gucu_ACS_S9 (void);
GUCU_LOCAL SCM gucu_ACS_STERLING (void);
GUCU_LOCAL SCM gucu_ACS_TTEE (void);
GUCU_LOCAL SCM gucu_ACS_UARROW (void);
GUCU_LOCAL SCM gucu_ACS_ULCORNER (void);
GUCU_LOCAL SCM gucu_ACS_URCORNER (void);
GUCU_LOCAL SCM gucu_ACS_VLINE (void);

GUCU_LOCAL SCM gucu_LINES (void);
GUCU_LOCAL SCM gucu_COLS (void);
GUCU_LOCAL SCM gucu_COLORS (void);
GUCU_LOCAL SCM gucu_COLOR_PAIRS (void);
GUCU_LOCAL SCM gucu_TABSIZE (void);
GUCU_LOCAL SCM gucu_set_TABSIZE (SCM x);
GUCU_LOCAL SCM gucu_stdscr (void);
GUCU_LOCAL SCM gucu_curscr (void);

GUCU_LOCAL void gucu_init_special (void);

#endif /* not CURS_SPEC_H */
