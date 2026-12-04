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

;; Each call to curscr and stdscr makes a new foreign object for the
;; same ncurses window.  Collecting those objects must not free the
;; window, which belongs to ncurses.  Previously, collecting a curscr
;; object called delwin on curscr, and collecting a second one freed it
;; again.

(use-modules (test automake-test-lib)
             (ncurses curses))

(automake-test
 (let ((mainwin (initscr)))
   (do ((i 0 (1+ i))) ((= i 50))
     (curscr)
     (stdscr))
   (gc)
   (gc)
   (let ((cur (curscr)))
     (addstr mainwin "hello")
     (refresh mainwin)
     (endwin)
     (newline)
     (format #t "curscr is a window: ~s~%" (window? cur))
     (format #t "stdscr is a window: ~s~%" (window? (stdscr)))
     (and (window? cur)
          (window? (stdscr))))))
