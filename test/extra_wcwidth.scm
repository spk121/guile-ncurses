;;;; -*- Mode: scheme; -*-

;;;; extra_wcwidth.scm -- check the widths that wcwidth returns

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

(use-modules (ncurses curses)
             (ncurses extra)
             (test automake-test-lib))

(setlocale LC_ALL "")
(automake-test
 (let ((checks
        (list (cons #\a 1)
              (cons #\x4e00 2)
              (cons (string #\a #\b #\x4e00) 4)
              (cons "a\nb" 2)
              (cons (normal #\a) 1)
              (cons (normal #\x4e00) 2)
              (cons (list (normal #\a) (bold #\b)) 2)
              (cons (logior A_ALTCHARSET 113) 1))))
   (let loop ((checks checks) (ok #t))
     (if (null? checks)
         ok
         (let* ((x (caar checks))
                (expected (cdar checks))
                (width (wcwidth x)))
           (format #t "~s --> ~s, expected ~s~%" x width expected)
           (loop (cdr checks) (and ok (eqv? width expected))))))))
