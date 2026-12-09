/*
  curs_func.h

  Copyright 2009, 2010, 2011, 2014, 2016 Free Software Foundation, Inc.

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

#ifndef CURS_FUNC_H
#define CURS_FUNC_H

#include <libguile.h>
#include "visibility.h"

GUCU_LOCAL SCM gucu_assume_default_colors (SCM fg, SCM bg);
GUCU_LOCAL SCM gucu_attr_off_x (SCM arg1, SCM arg2);
GUCU_LOCAL SCM gucu_attr_on_x (SCM arg1, SCM arg2);
GUCU_LOCAL SCM gucu_baudrate (void);
GUCU_LOCAL SCM gucu_beep (void);
GUCU_LOCAL SCM gucu_bkgd (SCM win, SCM ch);
GUCU_LOCAL SCM gucu_bkgdset_x (SCM win, SCM ch);
GUCU_LOCAL SCM gucu_border (SCM arg1, SCM arg2, SCM arg3, SCM arg4, SCM arg5,
                          SCM arg6, SCM arg7, SCM arg8, SCM arg9);
GUCU_LOCAL SCM gucu_can_change_color_p (void);
GUCU_LOCAL SCM gucu_cbreak (void);
GUCU_LOCAL SCM gucu_clear (SCM arg1);
GUCU_LOCAL SCM gucu_clearok (SCM arg1, SCM arg2);
GUCU_LOCAL SCM gucu_clrtobot (SCM arg1);
GUCU_LOCAL SCM gucu_clrtoeol (SCM arg1);
GUCU_LOCAL SCM gucu_COLOR_PAIR (SCM arg1);
GUCU_LOCAL SCM gucu_color_set (SCM arg1, SCM arg2);
GUCU_LOCAL SCM gucu_copywin (SCM arg1, SCM arg2, SCM arg3, SCM arg4, SCM arg5,
                           SCM arg6, SCM arg7, SCM arg8, SCM arg9);
GUCU_LOCAL SCM gucu_curs_set (SCM arg1);
GUCU_LOCAL SCM gucu_curses_version (void);
GUCU_LOCAL SCM gucu_def_prog_mode (void);
GUCU_LOCAL SCM gucu_def_shell_mode (void);
GUCU_LOCAL SCM gucu_define_key (SCM arg1, SCM arg2);
GUCU_LOCAL SCM gucu_delay_output (SCM arg1);
GUCU_LOCAL SCM gucu_delscreen (SCM arg1);
GUCU_LOCAL SCM gucu_derwin (SCM arg1, SCM arg2, SCM arg3, SCM arg4, SCM arg5);
GUCU_LOCAL SCM gucu_doupdate (void);
GUCU_LOCAL SCM gucu_dupwin (SCM arg1);
GUCU_LOCAL SCM gucu_echo (void);
GUCU_LOCAL SCM gucu_endwin (void);
GUCU_LOCAL SCM gucu_erase (SCM arg1);
GUCU_LOCAL SCM gucu_erasechar (void);
GUCU_LOCAL SCM gucu_filter (void);
GUCU_LOCAL SCM gucu_flash (void);
GUCU_LOCAL SCM gucu_flushinp (void);
GUCU_LOCAL SCM gucu_getbkgd (SCM arg1);
#if HAVE_WGETDELAY
GUCU_LOCAL SCM gucu_getdelay (SCM win);
#endif
GUCU_LOCAL SCM gucu_halfdelay (SCM arg1);
GUCU_LOCAL SCM gucu_has_colors_p (void);
GUCU_LOCAL SCM gucu_has_ic_p (void);
GUCU_LOCAL SCM gucu_has_il_p (void);
GUCU_LOCAL SCM gucu_has_key_p (SCM key);
#if HAVE_HAS_MOUSE
GUCU_LOCAL SCM gucu_has_mouse_p (void);
#endif
GUCU_LOCAL SCM gucu_idcok_x (SCM arg1, SCM arg2);
GUCU_LOCAL SCM gucu_idlok_x (SCM arg1, SCM arg2);
GUCU_LOCAL SCM gucu_immedok_x (SCM arg1, SCM arg2);
GUCU_LOCAL SCM gucu_initscr (void);
GUCU_LOCAL SCM gucu_init_color (SCM arg1, SCM arg2, SCM arg3, SCM arg4);
GUCU_LOCAL SCM gucu_init_pair (SCM arg1, SCM arg2, SCM arg3);
GUCU_LOCAL SCM gucu_intrflush (SCM arg2);
GUCU_LOCAL SCM gucu_isendwin_p (void);
GUCU_LOCAL SCM gucu_is_cleared_p (SCM win);
GUCU_LOCAL SCM gucu_is_idcok_p (SCM win);
GUCU_LOCAL SCM gucu_is_idlok_p (SCM win);
GUCU_LOCAL SCM gucu_is_immedok_p (SCM win);
GUCU_LOCAL SCM gucu_is_keypad_p (SCM win);
GUCU_LOCAL SCM gucu_is_leaveok_p (SCM win);
GUCU_LOCAL SCM gucu_is_linetouched_p (SCM arg1, SCM arg2);
GUCU_LOCAL SCM gucu_is_nodelay_p (SCM win);
GUCU_LOCAL SCM gucu_is_notimeout_p (SCM win);
#if defined(HAVE_IS_PAD) || ! defined(NCURSES_OPAQUE)
GUCU_LOCAL SCM gucu_is_pad_p (SCM win);
#endif
GUCU_LOCAL SCM gucu_is_scrollok_p (SCM win);
#if defined(HAVE_IS_SUBWIN) || ! defined(NCURSES_OPAQUE)
GUCU_LOCAL SCM gucu_is_subwin_p (SCM win);
#endif
GUCU_LOCAL SCM gucu_is_syncok_p (SCM win);
GUCU_LOCAL SCM gucu_is_wintouched_p (SCM arg1);
GUCU_LOCAL SCM gucu_KEY_F (SCM arg1);
GUCU_LOCAL SCM gucu_key_defined (SCM str);
GUCU_LOCAL SCM gucu_keyname (SCM arg1);
GUCU_LOCAL SCM gucu_keypad_x (SCM arg1, SCM arg2);
GUCU_LOCAL SCM gucu_killchar (void);
GUCU_LOCAL SCM gucu_leaveok_x (SCM arg1, SCM arg2);
GUCU_LOCAL SCM gucu_longname (void);
GUCU_LOCAL SCM gucu_meta_x (SCM bf);
GUCU_LOCAL SCM gucu_mouseinterval (SCM arg1);
GUCU_LOCAL SCM gucu_mvcur (SCM arg1, SCM arg2, SCM arg3, SCM arg4);
GUCU_LOCAL SCM gucu_mvderwin (SCM arg1, SCM arg2, SCM arg3);
GUCU_LOCAL SCM gucu_mvwin (SCM arg1, SCM arg2, SCM arg3);
GUCU_LOCAL SCM gucu_napms (SCM arg1);
GUCU_LOCAL SCM gucu_newpad (SCM arg1, SCM arg2);
GUCU_LOCAL SCM gucu_newwin (SCM arg1, SCM arg2, SCM arg3, SCM arg4, SCM name);
GUCU_LOCAL SCM gucu_nl (void);
GUCU_LOCAL SCM gucu_nocbreak (void);
GUCU_LOCAL SCM gucu_nodelay_x (SCM arg1, SCM arg2);
GUCU_LOCAL SCM gucu_noecho (void);
GUCU_LOCAL SCM gucu_nonl (void);
GUCU_LOCAL SCM gucu_noqiflush (void);
GUCU_LOCAL SCM gucu_noraw (void);
GUCU_LOCAL SCM gucu_notimeout_x (SCM arg1, SCM arg2);
GUCU_LOCAL SCM gucu_noutrefresh (SCM arg1);
GUCU_LOCAL SCM gucu_overlay (SCM arg1, SCM arg2);
GUCU_LOCAL SCM gucu_overwrite (SCM arg1, SCM arg2);
GUCU_LOCAL SCM gucu_PAIR_NUMBER (SCM arg1);
GUCU_LOCAL SCM gucu_pechochar (SCM arg1, SCM arg2);
GUCU_LOCAL SCM gucu_pnoutrefresh (SCM arg1, SCM arg2, SCM arg3, SCM arg4,
                                SCM arg5, SCM arg6, SCM arg7);
GUCU_LOCAL SCM gucu_prefresh (SCM arg1, SCM arg2, SCM arg3, SCM arg4, SCM arg5,
                            SCM arg6, SCM arg7);
GUCU_LOCAL SCM gucu_qiflush (void);
GUCU_LOCAL SCM gucu_raw (void);
GUCU_LOCAL SCM gucu_redrawwin (SCM arg1);
GUCU_LOCAL SCM gucu_refresh (SCM arg1);
GUCU_LOCAL SCM gucu_reset_prog_mode (void);
GUCU_LOCAL SCM gucu_reset_shell_mode (void);
GUCU_LOCAL SCM gucu_resetty (void);
GUCU_LOCAL SCM gucu_resize (SCM win, SCM lines, SCM columns);
GUCU_LOCAL SCM gucu_resizeterm (SCM lines, SCM columns);
GUCU_LOCAL SCM gucu_savetty (void);
GUCU_LOCAL SCM gucu_scr_dump (SCM arg1);
GUCU_LOCAL SCM gucu_scr_init (SCM arg1);
GUCU_LOCAL SCM gucu_scrl (SCM arg1, SCM arg2);
GUCU_LOCAL SCM gucu_scrollok_x (SCM arg1, SCM arg2);
GUCU_LOCAL SCM gucu_scr_restore (SCM arg1);
GUCU_LOCAL SCM gucu_scr_set (SCM arg1);
GUCU_LOCAL SCM gucu_setscrreg_x (SCM arg1, SCM arg2, SCM arg3);
GUCU_LOCAL SCM gucu_set_term (SCM arg1);
GUCU_LOCAL SCM gucu_setsyx (SCM y, SCM x);
GUCU_LOCAL SCM gucu_standend_x (SCM arg1);
GUCU_LOCAL SCM gucu_standout_x (SCM arg1);
GUCU_LOCAL SCM gucu_start_color (void);
GUCU_LOCAL SCM gucu_subpad (SCM arg1, SCM arg2, SCM arg3, SCM arg4, SCM arg5);
GUCU_LOCAL SCM gucu_subwin (SCM arg1, SCM arg2, SCM arg3, SCM arg4, SCM arg5,
                          SCM name);
GUCU_LOCAL SCM gucu_syncok_x (SCM arg1, SCM arg2);
GUCU_LOCAL SCM gucu_term_attrs (void);
GUCU_LOCAL SCM gucu_termname (void);
GUCU_LOCAL SCM gucu_timeout_x (SCM arg1, SCM arg2);
GUCU_LOCAL SCM gucu_typeahead_x (SCM arg1);
GUCU_LOCAL SCM gucu_unctrl (SCM arg1);
GUCU_LOCAL SCM gucu_ungetch (SCM arg1);
GUCU_LOCAL SCM gucu_use_default_colors (void);
GUCU_LOCAL SCM gucu_use_extended_names (SCM bf);
GUCU_LOCAL SCM gucu_use_env (SCM arg1);
GUCU_LOCAL SCM gucu_vidattr (SCM arg1);
GUCU_LOCAL SCM gucu_waddch (SCM arg1, SCM arg2);
GUCU_LOCAL SCM gucu_waddchnstr (SCM arg1, SCM arg2, SCM arg3);
GUCU_LOCAL SCM gucu_waddnstr (SCM arg1, SCM arg2, SCM arg3);
GUCU_LOCAL SCM gucu_wchgat (SCM arg1, SCM arg2, SCM arg3, SCM arg4);
GUCU_LOCAL SCM gucu_wcursyncup (SCM arg1);
GUCU_LOCAL SCM gucu_wdelch (SCM arg1);
GUCU_LOCAL SCM gucu_wechochar (SCM arg1, SCM arg2);
GUCU_LOCAL SCM gucu_wenclose_p (SCM arg1, SCM arg2, SCM arg3);
GUCU_LOCAL SCM gucu_wgetch (SCM arg1);
GUCU_LOCAL SCM gucu_whline (SCM arg1, SCM arg2, SCM arg3);
GUCU_LOCAL SCM gucu_winch (SCM arg1);
GUCU_LOCAL SCM gucu_winsch (SCM win, SCM ch);
GUCU_LOCAL SCM gucu_winsdelln (SCM arg1, SCM arg2);
GUCU_LOCAL SCM gucu_winsnstr (SCM arg1, SCM arg2, SCM arg3);
GUCU_LOCAL SCM gucu_wmove (SCM arg1, SCM arg2, SCM arg3);
GUCU_LOCAL SCM gucu_wredrawln (SCM arg1, SCM arg2, SCM arg3);
GUCU_LOCAL SCM gucu_wsyncup (SCM arg1);
GUCU_LOCAL SCM gucu_wsyncdown (SCM arg1);
GUCU_LOCAL SCM gucu_wtouchln (SCM arg1, SCM arg2, SCM arg3, SCM arg4);
GUCU_LOCAL SCM gucu_wvline (SCM arg1, SCM arg2, SCM arg3);

GUCU_LOCAL void gucu_init_function (void);
#endif /* not CURS_FUNC_H */
