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

;; In the wide build, a character cell can hold a base character and
;; combining characters, so instr can return more characters than the
;; window has columns.  It must not cut the line short, whether the
;; count is the default or larger than the line.  ncurses returns only
;; whole cells, so a count that ends inside a cell stops before it.

(use-modules (test automake-test-lib)
             (ncurses curses))

(setlocale LC_ALL "")
(automake-test
 (with-utf8-locale*
  (lambda ()
    (let* ((mainwin (initscr))
           (win (newwin 3 4 0 0))
           ;; Four cells, each an "e" with a combining acute accent.
           (line (string #\e #\x301 #\e #\x301 #\e #\x301 #\e #\x301)))
      (addstr win line #:y 1 #:x 0)
      (let ((default (instr win #:y 1 #:x 0))
            (oversized (instr win #:y 1 #:x 0 #:n 100))
            (limited (instr win #:y 1 #:x 0 #:n 3)))
        (endwin)
        (newline)
        (format #t "default: ~s~%" default)
        (format #t "n = 100: ~s~%" oversized)
        (format #t "n = 3: ~s~%" limited)
        (and (equal? default line)
             (equal? oversized line)
             (equal? limited (substring line 0 2))))))))
