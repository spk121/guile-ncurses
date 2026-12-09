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

;; delwin must refuse to free a window that still has subwindows, and
;; must leave the window usable.  Once the subwindows are freed, the
;; window can be freed.

(use-modules (test automake-test-lib)
             (ncurses curses))

(define (deleted? win)
  (catch 'misc-error
    (lambda () (delwin win) #t)
    (lambda (key . args) #f)))

(automake-test
 (let* ((mainwin (initscr))
        (parent (newwin 10 20 0 0))
        (child (derwin parent 5 10 1 1))
        (grandchild (subwin child 2 2 2 2))
        (parent-deleted-1 (deleted? parent))
        (child-deleted-1 (deleted? child))
        (parent-usable (and (window? parent)
                            (begin (addstr parent "x") #t)))
        (grandchild-deleted (deleted? grandchild))
        (child-deleted-2 (deleted? child))
        (parent-deleted-2 (deleted? parent)))
   (endwin)
   (newline)
   (format #t "parent deleted with a child: ~s~%" parent-deleted-1)
   (format #t "child deleted with a child: ~s~%" child-deleted-1)
   (format #t "parent usable after refused delwin: ~s~%" parent-usable)
   (format #t "grandchild deleted: ~s~%" grandchild-deleted)
   (format #t "child deleted: ~s~%" child-deleted-2)
   (format #t "parent deleted: ~s~%" parent-deleted-2)
   (and (not parent-deleted-1)
        (not child-deleted-1)
        parent-usable
        grandchild-deleted
        child-deleted-2
        parent-deleted-2
        (not (window? parent)))))
