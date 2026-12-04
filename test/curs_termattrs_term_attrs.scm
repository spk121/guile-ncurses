;; Copyright 2009, 2010, 2011, 2014, 2016, 2026 Free Software Foundation, Inc.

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

(use-modules (test automake-test-lib)
             (ncurses curses)
             (ice-9 format)
             (srfi srfi-1))

(automake-test
 (let ((win (initscr)))
   (start-color!)
   (clear win)
   (refresh win)
   ;; Each attribute is in term-attrs if the terminal has the
   ;; capability that turns it on.
   (let* ((ta (term-attrs))
          (caps (list (list "ALTCHARSET" A_ALTCHARSET "smacs")
                      (list "BLINK" A_BLINK "blink")
                      (list "BOLD" A_BOLD "bold")
                      (list "DIM" A_DIM "dim")
                      (list "INVIS" A_INVIS "invis")
                      (list "PROTECT" A_PROTECT "prot")
                      (list "REVERSE" A_REVERSE "rev")
                      (list "STANDOUT" A_STANDOUT "smso")
                      (list "UNDERLINE" A_UNDERLINE "smul")))
          (results
           (cons (list "COLOR" (logtest ta A_COLOR) (has-colors?))
                 (map (lambda (cap)
                        (list (car cap)
                              (logtest ta (cadr cap))
                              (string? (tiget (caddr cap)))))
                      caps))))
     (endwin)
     (newline)
     (format #t "attribute  term-attrs  terminfo~%")
     (for-each (lambda (r)
                 (format #t "~10a ~11a ~a~%" (car r) (cadr r) (caddr r)))
               results)
     (maybe-sleep 2)
     (every (lambda (r) (eq? (cadr r) (caddr r))) results))))
