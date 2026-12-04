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

;; delscreen frees the windows of a form, and a new window can then be
;; allocated at the same address as one of them.  Freeing the form
;; afterwards must not release the new window: it must still count as
;; in use by its own form.  Previously, forms recorded their windows
;; by address, so freeing the old form released the new window, which
;; delwin then freed while its form still used it.

(use-modules (test automake-test-lib)
             (ncurses curses)
             (ncurses form)
             (srfi srfi-1))

(define (deleted? win)
  (catch 'misc-error
    (lambda () (delwin win) #t)
    (lambda (key . args) #f)))

(define (make-form-with-windows)
  (let ((frm (new-form (list (new-field 1 10 0 0 0 0))))
        (win (newwin 5 20 0 0))
        (sub (newwin 3 18 1 1)))
    (set-form-win! frm win)
    (set-form-sub! frm sub)
    (list frm win sub)))

(automake-test
 (let* ((tmpl-1 (string-copy "gucuXXXXXX"))
        (tmpl-2 (string-copy "gucuXXXXXX"))
        (port-1 (mkstemp! tmpl-1))
        (port-2 (mkstemp! tmpl-2))
        (scr-2 (newterm "xterm" port-2 port-2))
        (scr-1 (newterm "xterm" port-1 port-1))
        (old (map (lambda (i) (make-form-with-windows)) (iota 10))))
   (endwin)
   (set-term scr-2)
   (endwin)
   (delscreen scr-1)
   ;; New windows, some of which are likely to reuse the addresses of
   ;; the freed ones, each used by a form.
   (let ((new (map (lambda (i) (make-form-with-windows)) (iota 20))))
     (for-each (lambda (x) (free-form (car x))) old)
     (let ((in-use (map (lambda (x)
                          (not (or (deleted? (cadr x))
                                   (deleted? (caddr x)))))
                        new)))
       (for-each (lambda (x)
                   (free-form (car x))
                   (delwin (caddr x))
                   (delwin (cadr x)))
                 new)
       (endwin)
       (delscreen scr-2)
       (close port-1)
       (close port-2)
       (delete-file tmpl-1)
       (delete-file tmpl-2)
       (newline)
       (format #t "new windows still in use: ~s~%" in-use)
       (and (every identity in-use))))))
