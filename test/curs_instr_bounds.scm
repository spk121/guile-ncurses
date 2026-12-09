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

;; instr must handle a count of zero, counts larger than the rest of
;; the line, including the largest int, and must reject counts below
;; -1.

(use-modules (test automake-test-lib)
             (ncurses curses))

(define (out-of-range? thunk)
  (catch 'out-of-range
    (lambda () (thunk) #f)
    (lambda (key . args) #t)))

(automake-test
 (let* ((mainwin (initscr))
        (win (newwin 3 10 0 0)))
   (addstr win "abcdefghij" #:y 1 #:x 0)
   (let* ((none (instr win #:y 1 #:x 0 #:n 0))
          (some (instr win #:y 1 #:x 2 #:n 3))
          (rest (instr win #:y 1 #:x 4))
          (more (instr win #:y 1 #:x 4 #:n 1000))
          (most (instr win #:y 1 #:x 4 #:n 2147483647))
          (bad (out-of-range? (lambda () (instr win #:y 1 #:x 0 #:n -2)))))
     (endwin)
     (newline)
     (format #t "n = 0: ~s~%" none)
     (format #t "n = 3: ~s~%" some)
     (format #t "n = -1: ~s~%" rest)
     (format #t "n = 1000: ~s~%" more)
     (format #t "n = 2147483647: ~s~%" most)
     (format #t "n = -2 rejected: ~s~%" bad)
     (and (equal? none "")
          (equal? some "cde")
          (equal? rest "efghij")
          (equal? more "efghij")
          (equal? most "efghij")
          bad))))
