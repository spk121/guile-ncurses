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

;; delwin must refuse to free the window or subwindow of a form, and the
;; form must keep working.  Replacing the form's window releases the old
;; one, and once the form is gone, its windows can be freed.

(use-modules (test automake-test-lib)
             (ncurses curses)
             (ncurses form))

(define (deleted? win)
  (catch 'misc-error
    (lambda () (delwin win) #t)
    (lambda (key . args) #f)))

(automake-test
 (let* ((mainwin (initscr))
        (old-win (newwin 10 20 0 0))
        (win (newwin 10 20 0 0))
        (sub (derwin win 6 18 2 1))
        (obj (new-form (list (new-field 1 10 0 0 0 0)))))
   (set-form-win! obj old-win)
   (set-form-win! obj win)
   (set-form-sub! obj sub)
   (let* ((old-win-deleted (deleted? old-win))
          (win-deleted-1 (deleted? win))
          (sub-deleted-1 (deleted? sub))
          (posted (begin (post-form obj) (refresh mainwin)
                         (unpost-form obj) #t))
          (still-windows (and (window? win) (window? sub)))
          (sub-deleted-2 (begin (free-form obj) (deleted? sub)))
          (win-deleted-2 (deleted? win)))
     (endwin)
     (newline)
     (format #t "replaced window deleted: ~s~%" old-win-deleted)
     (format #t "window deleted while in use: ~s~%" win-deleted-1)
     (format #t "subwindow deleted while in use: ~s~%" sub-deleted-1)
     (format #t "posted after refused delwin: ~s~%" posted)
     (format #t "subwindow deleted after free-form: ~s~%" sub-deleted-2)
     (format #t "window deleted after free-form: ~s~%" win-deleted-2)
     (and old-win-deleted
          (not win-deleted-1)
          (not sub-deleted-1)
          posted
          still-windows
          sub-deleted-2
          win-deleted-2))))
