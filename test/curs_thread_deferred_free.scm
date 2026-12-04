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

;; Garbage collected objects are freed by an async in the thread that
;; uses curses.  Frees that were scheduled in the thread that loaded
;; the library must be run in the thread that later calls initscr.
;; Previously, they stayed scheduled in the old thread, and frees
;; deferred afterwards were never scheduled at all.

(use-modules (test automake-test-lib)
             (ice-9 threads)
             (ncurses curses)
             (ncurses form))

(define deferred-free-count (@@ (ncurses curses) %deferred-free-count))

(define (frees-queued)
  (car (deferred-free-count)))

(define (frees-run)
  (cadr (deferred-free-count)))

;; Call (gc) until THUNK returns true, giving up after about two
;; seconds.
(define (wait-until thunk)
  (let loop ((i 0))
    (cond ((thunk) #t)
          ((>= i 100) #f)
          (else
           (gc)
           (usleep 20000)
           (loop (1+ i))))))

(automake-test
 ;; With asyncs blocked, deferred frees can't run in this thread.
 (call-with-blocked-asyncs
  (lambda ()
    (let ((queued-start (frees-queued))
          (run-start (frees-run)))
      (do ((i 0 (1+ i))) ((= i 200))
        (new-field 1 10 0 0 0 0))
      (let* ((queued
              (wait-until (lambda () (> (frees-queued) queued-start))))
             (run-in-new-thread
              (join-thread
               (call-with-new-thread
                (lambda ()
                  (initscr)
                  (let ((run (wait-until
                              (lambda () (> (frees-run) run-start)))))
                    (endwin)
                    run))))))
        (newline)
        (format #t "frees queued in the old thread: ~s~%" queued)
        (format #t "frees run in the new thread: ~s~%" run-in-new-thread)
        (and queued run-in-new-thread))))))
