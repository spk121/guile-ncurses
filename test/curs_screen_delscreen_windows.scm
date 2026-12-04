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

;; delscreen frees every window of the screen.  Afterwards, the
;; screen's windows, subwindows, panels and stdscr must no longer be
;; windows, so that using them raises an error instead of touching
;; freed memory, and collecting them must not free them again.  This
;; includes windows made from them while another screen was current,
;; such as subwindows and duplicates, which ncurses puts on the screen
;; of the original window.  The windows of another screen must not be
;; affected.  Previously, delwin
;; and the garbage collector freed the windows a second time.

(use-modules (test automake-test-lib)
             (ncurses curses)
             (ncurses panel))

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

(define (wrong-type-arg? thunk)
  (catch 'wrong-type-arg
    (lambda () (thunk) #f)
    (lambda (key . args) #t)))

(define (make-junk-windows n)
  (do ((i 0 (1+ i))) ((= i n))
    (newwin 1 1 0 0)))

(automake-test
 (let* ((tmpl-1 (string-copy "gucuXXXXXX"))
        (tmpl-2 (string-copy "gucuXXXXXX"))
        (port-1 (mkstemp! tmpl-1))
        (port-2 (mkstemp! tmpl-2))
        (scr-1 (newterm "xterm" port-1 port-1))
        (std-1 (stdscr))
        (win-1 (newwin 5 10 0 0))
        (sub-1 (derwin win-1 2 2 1 1))
        (pan-1 (newwin 3 3 0 0))
        (scr-2 (newterm "xterm" port-2 port-2))
        (win-2 (newwin 5 10 0 0))
        ;; Made from windows of the first screen while the second is
        ;; current.
        (made-1 (list (derwin win-1 2 2 0 0)
                      (subwin win-1 2 2 0 0)
                      (dupwin win-1)
                      (derwin std-1 2 2 0 0))))
   (make-panel! pan-1)
   (set-term scr-1)
   ;; Discarded windows, some of which may still be waiting to be
   ;; freed when the screen is deleted.
   (make-junk-windows 100)
   (gc)
   (endwin)
   (delscreen scr-1)
   (let* ((start (frees-run))
          (not-windows (not (or (window? std-1) (window? win-1)
                                (window? sub-1) (window? pan-1))))
          (made-not-windows (not (or-map window? made-1)))
          (not-panel (not (panel? pan-1)))
          (delwin-refused (wrong-type-arg? (lambda () (delwin win-1))))
          (addstr-refused (wrong-type-arg? (lambda () (addstr win-1 "x"))))
          (other-is-window (window? win-2))
          (other-usable (begin
                          (set-term scr-2)
                          (addstr win-2 "hello")
                          (refresh win-2)
                          #t)))
     ;; Collect the windows of the deleted screen.
     (set! std-1 #f)
     (set! win-1 #f)
     (set! sub-1 #f)
     (set! pan-1 #f)
     (set! made-1 #f)
     (make-junk-windows 100)
     (let* ((freed (wait-for-frees start 25))
            (other-deleted (delwin win-2)))
       (endwin)
       (delscreen scr-2)
       (close port-1)
       (close port-2)
       (delete-file tmpl-1)
       (delete-file tmpl-2)
       (newline)
       (format #t "deleted screen's windows are not windows: ~s~%"
               not-windows)
       (format #t "windows made from them are not windows: ~s~%"
               made-not-windows)
       (format #t "deleted screen's panel is not a panel: ~s~%" not-panel)
       (format #t "delwin refused: ~s~%" delwin-refused)
       (format #t "addstr refused: ~s~%" addstr-refused)
       (format #t "other screen's window is a window: ~s~%"
               other-is-window)
       (format #t "other screen's window usable: ~s~%" other-usable)
       (format #t "discarded objects freed: ~s~%" freed)
       (format #t "other screen's window deleted: ~s~%" other-deleted)
       (and not-windows
            made-not-windows
            not-panel
            delwin-refused
            addstr-refused
            other-is-window
            other-usable
            freed
            other-deleted)))))
