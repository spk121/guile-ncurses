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

;; set-field-type! with TYPE_ENUM must keep every keyword, including
;; the last one, and must reject an empty or non-string keyword list.

(use-modules (test automake-test-lib)
             (ncurses curses)
             (ncurses form))

(define (type-in frm str)
  (form-driver frm REQ_CLR_FIELD)
  (string-for-each (lambda (c) (form-driver frm (char->integer c))) str))

(define (valid? frm)
  (catch 'misc-error
    (lambda () (eqv? E_OK (form-driver frm REQ_VALIDATION)))
    (lambda (key . args) #f)))

(define (wrong-type-arg? thunk)
  (catch 'wrong-type-arg
    (lambda () (thunk) #f)
    (lambda (key . args) #t)))

(automake-test
 (let* ((mainwin (initscr))
        (field1 (new-field 1 10 0 0 0 0))
        (field2 (new-field 1 10 2 0 0 0))
        (ret (set-field-type! field1 'TYPE_ENUM
                              '("apple" "banana" "cherry") 0 0))
        (frm (new-form (list field1 field2))))
   (post-form frm)
   (let* ((first-ok (begin (type-in frm "apple") (valid? frm)))
          (last-ok (begin (type-in frm "cherry") (valid? frm)))
          (bad-ok (begin (type-in frm "zzz") (valid? frm)))
          (empty-rejected
           (wrong-type-arg?
            (lambda () (set-field-type! field1 'TYPE_ENUM '() 0 0))))
          (non-string-rejected
           (wrong-type-arg?
            (lambda () (set-field-type! field1 'TYPE_ENUM '("a" 5) 0 0)))))
     (unpost-form frm)
     (endwin)
     (newline)
     (format #t "set-field-type! returns: ~s~%" ret)
     (format #t "first keyword valid: ~s~%" first-ok)
     (format #t "last keyword valid: ~s~%" last-ok)
     (format #t "non-keyword valid: ~s~%" bad-ok)
     (format #t "empty list rejected: ~s~%" empty-rejected)
     (format #t "non-string rejected: ~s~%" non-string-rejected)
     (and (eqv? ret E_OK)
          first-ok
          last-ok
          (not bad-ok)
          empty-rejected
          non-string-rejected))))
