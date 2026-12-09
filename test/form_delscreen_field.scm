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
;; delscreen frees the working window of each field made on the
;; screen.  Freeing such a field afterwards, whether by free-field or
;; by the garbage collector, must not delete that window again.  This
;; happens to a field still held by a <field> from current-field.  The
;; field is leaked instead.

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

;; Make a form of one field, and return the field and the <field>
;; that current-field gives for it.  The form itself is freed.
(define (make-field)
  (let* ((fld (new-field 1 10 0 0 0 0))
         (frm (new-form (list fld))))
    (post-form frm)
    (let ((cur (current-field frm)))
      (unpost-form frm)
      (free-form frm)
      (list fld cur))))

(automake-test
 (let* ((tmpl (string-copy "gucuXXXXXX"))
        (port (mkstemp! tmpl))
        (scr (newterm "xterm" port port))
        (fields (map (lambda (i) (make-field)) (iota 20))))
   (endwin)
   (delscreen scr)
   ;; A screen to be current while the fields are freed.
   (let* ((tmpl2 (string-copy "gucuXXXXXX"))
          (port2 (mkstemp! tmpl2))
          (scr2 (newterm "xterm" port2 port2))
          (start (frees-run)))
     ;; Free the fields themselves, and let the collector free the
     ;; <field>s from current-field, which hold them too.
     (for-each (lambda (f) (free-field (car f))) fields)
     (set! fields #f)
     (let* ((collected (wait-for-frees start 20)))
       (endwin)
       (delscreen scr2)
       (close port)
       (close port2)
       (delete-file tmpl)
       (delete-file tmpl2)
       (newline)
       (format #t "fields from current-field collected: ~s~%" collected)
       collected))))
