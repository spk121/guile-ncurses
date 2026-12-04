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

;; After free-form, a form must not be accepted by procedures that
;; operate on forms.  Previously, its NULL FORM * was handed to
;; ncurses, which either applied the operation to its global default
;; form or, in the case of current-field, aborted the process.

(use-modules (test automake-test-lib)
             (ncurses curses)
             (ncurses form))

(define (wrong-type-arg? thunk)
  (catch 'wrong-type-arg
    (lambda () (thunk) #f)
    (lambda (key . args) #t)))

(automake-test
 (let* ((mainwin (initscr))
        (win (newwin 5 5 0 0))
        (frm (new-form (list (new-field 1 10 0 0 0 0)))))
   (free-form frm)
   (let ((is-form (form? frm))
         (current-field-rejected
          (wrong-type-arg? (lambda () (current-field frm))))
         (set-form-win-rejected
          (wrong-type-arg? (lambda () (set-form-win! frm win))))
         (set-form-sub-rejected
          (wrong-type-arg? (lambda () (set-form-sub! frm win))))
         (set-form-opts-rejected
          (wrong-type-arg? (lambda () (set-form-opts! frm 0)))))
     ;; Freeing a form a second time is harmless.
     (free-form frm)
     (endwin)
     (newline)
     (format #t "form? after free-form: ~s~%" is-form)
     (format #t "current-field rejected: ~s~%" current-field-rejected)
     (format #t "set-form-win! rejected: ~s~%" set-form-win-rejected)
     (format #t "set-form-sub! rejected: ~s~%" set-form-sub-rejected)
     (format #t "set-form-opts! rejected: ~s~%" set-form-opts-rejected)
     (and (not is-form)
          current-field-rejected
          set-form-win-rejected
          set-form-sub-rejected
          set-form-opts-rejected))))
