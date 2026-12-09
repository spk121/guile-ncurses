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

;; An error raised by the port given to putwin or getwin is raised by
;; putwin or getwin, and they still work afterwards.

(use-modules (test automake-test-lib)
             (ncurses curses)
             (rnrs bytevectors)
             (rnrs io ports))

;; The port is unbuffered, so that putwin itself calls its write
;; procedure.
(define (failing-output-port)
  (let ((port (make-custom-binary-output-port
               "failing" (lambda (bv start count) (error "write failed"))
               #f #f #f)))
    (setvbuf port 'none)
    port))

(define (failing-input-port)
  (make-custom-binary-input-port
   "failing" (lambda (bv start count) (error "read failed")) #f #f #f))

(define (error-message thunk)
  (catch 'misc-error
    (lambda () (thunk) #f)
    (lambda (key subr message args rest)
      (apply format #f message args))))

(automake-test
 (let* ((mainwin (initscr))
        (win (newwin 5 5 5 5)))
   (addstr win "zzz" #:y 0 #:x 0)
   (let* ((write-error
           (error-message (lambda () (putwin win (failing-output-port)))))
          (read-error
           (error-message (lambda () (getwin (failing-input-port)))))
          (windata (call-with-bytevector-output-port
                    (lambda (port) (putwin win port))))
          (win2 (getwin (open-bytevector-input-port windata)))
          (contents (and win2 (instr win2 #:y 0 #:x 0 #:n 3))))
     (endwin)
     (newline)
     (format #t "putwin error: ~s~%" write-error)
     (format #t "getwin error: ~s~%" read-error)
     (format #t "contents afterwards: ~s~%" contents)
     (and (equal? write-error "write failed")
          (equal? read-error "read failed")
          (equal? contents "zzz")))))
