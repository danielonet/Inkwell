;;; A small Lisp sample for trying out the colors.
#| Counts the greetings it has given. |#
(defvar *count* 0)

(defun greet (name &optional loud)
  "Says hello to NAME, in capitals if LOUD."
  (incf *count*)
  (let ((text (format nil "Hello, ~a! (greeting number ~d)" name *count*)))
    (if loud
        (string-upcase text)
        text)))

(defun greet-all (names)
  (dolist (name names)
    (format t "~a~%" (greet name (> (length name) 3)))))

(greet-all '("one" "two" "three"))
(print (list 1 2.5 -3 nil t))
