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

;; A posted form and its windows may become unreachable at the same time.
;; Guile does not order finalizers, so the windows may be finalized
;; before the form, which unposts the form and so draws on them.  The
;; windows must stay valid until the form is done with them.

(use-modules (test automake-test-lib)
             (ncurses curses)
             (ncurses form))

(define (make-posted)
  (let* ((win (newwin 10 20 0 0))
         (sub (derwin win 6 18 2 1))
         (obj (new-form (list (new-field 1 10 0 0 0 0)))))
    (set-form-win! obj win)
    (set-form-sub! obj sub)
    (post-form obj)
    #t))

(automake-test
 (let ((mainwin (initscr)))
   (do ((i 0 (1+ i))) ((= i 100))
     (make-posted))
   (gc)
   (gc)
   (gc)
   (addstr mainwin "done")
   (refresh mainwin)
   (endwin)
   (newline)
   #t))
