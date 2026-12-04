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

;; delscreen frees the windows of a form that is still posted.
;; Freeing the form afterwards, whether by free-form or by the garbage
;; collector, must not unpost it, because that would touch the freed
;; windows.  The form is leaked instead.

(use-modules (test automake-test-lib)
             (ncurses curses)
             (ncurses form)
             (srfi srfi-1))

;; Garbage collected objects are freed later, by an async in the
;; curses thread, so wait for at least N deferred frees to have run
;; since START, giving up after about two seconds.
(define deferred-free-count (@@ (ncurses curses) %deferred-free-count))

(define (frees-run)
  (cadr (deferred-free-count)))

(define (wait-for-frees start n)
  (let loop ((i 0))
    (cond ((>= (- (frees-run) start) n) #t)
          ((>= i 100) #f)
          (else
           (gc)
           (usleep 20000)
           (loop (1+ i))))))

;; Return a posted form, followed by its field, window and subwindow.
(define (make-posted-form)
  (let* ((fld (new-field 1 10 0 0 0 0))
         (frm (new-form (list fld)))
         (win (newwin 5 20 0 0))
         (sub (newwin 3 18 1 1)))
    (set-form-win! frm win)
    (set-form-sub! frm sub)
    (post-form frm)
    (list frm fld win sub)))

(automake-test
 (let* ((tmpl (string-copy "gucuXXXXXX"))
        (port (mkstemp! tmpl))
        (scr (newterm "xterm" port port))
        (one (make-posted-form))
        ;; Discarded forms, kept until the screen is deleted so that
        ;; they are collected afterwards.
        (others (map (lambda (i) (make-posted-form)) (iota 20))))
   (endwin)
   (delscreen scr)
   (let* ((start (frees-run))
          ;; Keep the fields and windows, so that the deferred frees
          ;; that run are those of the forms.
          (kept (append (cdr one) (append-map cdr others))))
     (set! others #f)
     (let* ((freed (begin (free-form (car one)) #t))
            (collected (wait-for-frees start 5)))
       (close port)
       (delete-file tmpl)
       (newline)
       (format #t "free-form after delscreen: ~s~%" freed)
       (format #t "discarded forms collected: ~s~%" collected)
       (format #t "fields and windows kept: ~s~%" (length kept))
       (and freed collected)))))
