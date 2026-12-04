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

;; delwin must refuse to free the window or subwindow of a menu, and the
;; menu must keep working.  Replacing the menu's window releases the old
;; one.

(use-modules (test automake-test-lib)
             (ncurses curses)
             (ncurses menu))

(define (deleted? win)
  (catch 'misc-error
    (lambda () (delwin win) #t)
    (lambda (key . args) #f)))

(automake-test
 (let* ((mainwin (initscr))
        (old-win (newwin 10 20 0 0))
        (win (newwin 10 20 0 0))
        (sub (derwin win 6 18 2 1))
        (obj (new-menu (list (new-item "a" "b") (new-item "c" "d")))))
   (set-menu-win! obj old-win)
   (set-menu-win! obj win)
   (set-menu-sub! obj sub)
   (let* ((old-win-deleted (deleted? old-win))
          (win-deleted-1 (deleted? win))
          (sub-deleted-1 (deleted? sub))
          (posted (begin (post-menu obj) (refresh mainwin)
                         (unpost-menu obj) #t)))
     (endwin)
     (newline)
     (format #t "replaced window deleted: ~s~%" old-win-deleted)
     (format #t "window deleted while in use: ~s~%" win-deleted-1)
     (format #t "subwindow deleted while in use: ~s~%" sub-deleted-1)
     (format #t "posted after refused delwin: ~s~%" posted)
     (and old-win-deleted
          (not win-deleted-1)
          (not sub-deleted-1)
          posted
          (window? win)
          (window? sub)))))
