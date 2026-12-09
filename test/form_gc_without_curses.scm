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

;; A program may use (ncurses form) without (ncurses curses).  The
;; fields it discards must still be freed.  Previously, the deferred frees
;; were only set up by (ncurses curses), so the GC free function threw
;; an error and nothing was freed.

(use-modules (test automake-test-lib)
             (ncurses form))

(define deferred-free-count (@@ (ncurses form) %deferred-free-count))

(define (frees-run)
  (cadr (deferred-free-count)))

;; Wait for at least N deferred frees to have run since START, giving
;; up after about two seconds.
(define (wait-for-frees start n)
  (let loop ((i 0))
    (cond ((>= (- (frees-run) start) n) #t)
          ((>= i 100) #f)
          (else
           (gc)
           (usleep 20000)
           (loop (1+ i))))))

(automake-test
 (let ((start (frees-run)))
   (do ((i 0 (1+ i))) ((= i 200))
     (new-field 1 10 0 0 0 0))
   ;; The collector is conservative, so only ask that a quarter of the
   ;; fields be freed.
   (let ((freed (wait-for-frees start 50)))
     (format #t "deferred frees run: ~s~%" (- (frees-run) start))
     freed)))
