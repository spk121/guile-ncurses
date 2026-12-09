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
;; set-field-type! must take TYPE_INTEGER, and the field must then
;; accept only integers in its range.

(use-modules (test automake-test-lib)
             (ncurses curses)
             (ncurses form))

(define (type-in frm str)
  (form-driver frm REQ_CLR_FIELD)
  (string-for-each (lambda (c) (form-driver frm c)) str))

(define (valid? frm)
  (catch 'misc-error
    (lambda () (eqv? E_OK (form-driver frm REQ_VALIDATION)))
    (lambda (key . args) #f)))

(automake-test
 (let* ((mainwin (initscr))
        (field1 (new-field 1 10 0 0 0 0))
        (field2 (new-field 1 10 2 0 0 0))
        (ret (set-field-type! field1 'TYPE_INTEGER 0 1 50))
        (type (field-type field1))
        (frm (new-form (list field1 field2))))
   (post-form frm)
   (let* ((in-range (begin (type-in frm "42") (valid? frm)))
          (too-big (begin (type-in frm "99") (valid? frm)))
          (decimal-point (begin (type-in frm "4") (form-driver frm #\.)))
          (last-digit (form-driver frm #\5))
          (decimal-valid (valid? frm)))
     (unpost-form frm)
     (endwin)
     (newline)
     (format #t "set-field-type! returns: ~s~%" ret)
     (format #t "field-type: ~s~%" type)
     (format #t "42 valid: ~s~%" in-range)
     (format #t "99 valid: ~s~%" too-big)
     (format #t "decimal point result: ~s~%" decimal-point)
     (format #t "resulting value valid: ~s~%" decimal-valid)
     (and (eqv? ret E_OK)
          (eq? type 'TYPE_INTEGER)
          in-range
          (not too-big)
          (eqv? last-digit E_OK)
          (if (eqv? decimal-point E_OK)
              (not decimal-valid)
              (and (or (eqv? decimal-point E_REQUEST_DENIED)
                       (eqv? decimal-point E_UNKNOWN_COMMAND))
                   decimal-valid))))))
