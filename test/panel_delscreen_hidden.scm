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

;; delscreen must delete all of the panels of the screen, including
;; hidden ones, which are not in ncurses's stack of panels, and must
;; leave the panels of other screens alone.  Previously, hidden panels
;; were leaked.  Panels deleted by del-panel! or by collecting their
;; window must not be deleted again by delscreen.

(use-modules (test automake-test-lib)
             (ncurses curses)
             (ncurses panel))

(define panel-count (@@ (ncurses curses) %panel-count))

;; Garbage collected objects are freed later, by an async in the
;; curses thread, so wait until there are at most N panels, giving up
;; after about two seconds.
(define (wait-for-panel-count n)
  (let loop ((i 0))
    (cond ((<= (panel-count) n) #t)
          ((>= i 100) #f)
          (else
           (gc)
           (usleep 20000)
           (loop (1+ i))))))

(define (make-junk-panels n)
  (do ((i 0 (1+ i))) ((= i n))
    (let ((win (newwin 1 1 0 0)))
      (make-panel! win)
      (hide-panel win))))

(automake-test
 (let* ((tmpl-1 (string-copy "gucuXXXXXX"))
        (tmpl-2 (string-copy "gucuXXXXXX"))
        (port-1 (mkstemp! tmpl-1))
        (port-2 (mkstemp! tmpl-2))
        (start (panel-count))
        (scr-2 (newterm "xterm" port-2 port-2))
        (other (newwin 3 3 0 0))
        (scr-1 (newterm "xterm" port-1 port-1))
        (shown (newwin 3 3 0 0))
        (hidden (newwin 3 3 0 0))
        (deleted (newwin 3 3 0 0)))
   (make-panel! other)
   (make-panel! shown)
   (make-panel! hidden)
   (make-panel! deleted)
   (hide-panel hidden)
   ;; Panels whose windows are collected before the screen is deleted.
   (make-junk-panels 20)
   (let* ((collected (wait-for-panel-count (+ start 4 15)))
          ;; Block asyncs, so that no deferred frees of the remaining
          ;; collected panels run between the counts.
          (counts (call-with-blocked-asyncs
                   (lambda ()
                     (let ((before (panel-count)))
                       (del-panel! deleted)
                       (cons before (panel-count))))))
          (made (- (car counts) start)))
     (let ((after-del-panel (- (cdr counts) start)))
       (endwin)
       (set-term scr-2)
       (endwin)
       (delscreen scr-1)
       (let* ((after-delscreen (- (panel-count) start))
              (other-is-panel (panel? other))
              (other-usable (begin
                              (hide-panel other)
                              (show-panel other)
                              (update-panels)
                              #t)))
         (del-panel! other)
         (let ((at-end (- (panel-count) start)))
           (delscreen scr-2)
           (close port-1)
           (close port-2)
           (delete-file tmpl-1)
           (delete-file tmpl-2)
           (newline)
           (format #t "collected panels deleted: ~s~%" collected)
           (format #t "panels left: ~s~%" made)
           (format #t "after del-panel!: ~s~%" after-del-panel)
           (format #t "after delscreen: ~s~%" after-delscreen)
           (format #t "other screen's panel is a panel: ~s~%"
                   other-is-panel)
           (format #t "other screen's panel usable: ~s~%" other-usable)
           (format #t "at end: ~s~%" at-end)
           (and collected
                (<= 4 made 19)
                (= after-del-panel (- made 1))
                (= after-delscreen 1)
                other-is-panel
                other-usable
                (= at-end 0))))))))
