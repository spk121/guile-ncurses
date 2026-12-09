;; Copyright 2026 Free Software Foundation, Inc.

;; This file is part of Guile-Ncurses.

;; Guile-Ncurses is free software: you can redistribute it and/or
;; modify it under the terms of the GNU Lesser General Public License
;; as published by the Free Software Foundation, either version 3 of
;; the License, or (at your option) any later version.

;; Guile-Ncurses is distributed in the hope that it will be useful,
;; but WITHOUT ANY WARRANTY; without even the implied warranty of
;; MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
;; Lesser General Public License for more details.

;; You should have received a copy of the GNU Lesser General Public
;; License along with Guile-Ncurses.  If not, see
;; <http://www.gnu.org/licenses/>.
;; ungetch given a key code, such as KEY_DOWN, must give the key code
;; back to getch, not a character.

(use-modules (test automake-test-lib)
	     (ncurses curses))

(automake-test
 (let ((win (initscr)))
   (cbreak!)
   (noecho!)
   (keypad! win #t)
   (ungetch KEY_DOWN)
   (let ((c (getch win)))
     (endwin)
     (newline)
     (format #t "getch: ~s~%" c)
     (eqv? c KEY_DOWN))))
