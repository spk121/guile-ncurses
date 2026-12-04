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

;; free-form, free-field and item=? must reject foreign objects of
;; the wrong type instead of handing them to ncurses.

(use-modules (test automake-test-lib)
             (ncurses curses)
             (ncurses form)
             (ncurses menu))

(define (wrong-type-arg? thunk)
  (catch 'wrong-type-arg
    (lambda () (thunk) #f)
    (lambda (key . args) #t)))

(automake-test
 (let* ((mainwin (initscr))
        (win (newwin 5 5 0 0))
        (field (new-field 1 10 0 0 0 0))
        (frm (new-form (list (new-field 1 10 1 0 0 0))))
        (item (new-item "a" "b"))
        (free-form-win (wrong-type-arg? (lambda () (free-form win))))
        (free-form-field (wrong-type-arg? (lambda () (free-form field))))
        (free-field-form (wrong-type-arg? (lambda () (free-field frm))))
        (item-eq-win (wrong-type-arg? (lambda () (item=? item win)))))
   (endwin)
   (newline)
   (format #t "free-form rejects window: ~s~%" free-form-win)
   (format #t "free-form rejects field: ~s~%" free-form-field)
   (format #t "free-field rejects form: ~s~%" free-field-form)
   (format #t "item=? rejects window: ~s~%" item-eq-win)
   (and free-form-win
        free-form-field
        free-field-form
        item-eq-win
        (window? win)
        (field? field)
        (form? frm)
        (item=? item item))))
