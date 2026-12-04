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

(automake-test
 (let* ((mainwin (initscr))
        (start (frees-run)))
   (do ((i 0 (1+ i))) ((= i 50))
     (curscr)
     (stdscr))
   ;; The collector is conservative, so only ask that a quarter of
   ;; the 100 discarded objects be freed.
   (let ((freed (wait-for-frees start 25))
         (cur (curscr)))
     (addstr mainwin "hello")
     (refresh mainwin)
     (endwin)
     (newline)
     (format #t "discarded objects freed: ~s~%" freed)
     (format #t "curscr is a window: ~s~%" (window? cur))
     (format #t "stdscr is a window: ~s~%" (window? (stdscr)))
     (and freed
          (window? cur)
          (window? (stdscr))))))
