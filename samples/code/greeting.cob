      *> A small COBOL sample for trying out the colors.
       IDENTIFICATION DIVISION.
       PROGRAM-ID. GREETING.
       AUTHOR. INKWELL.

       DATA DIVISION.
       WORKING-STORAGE SECTION.
       01 WS-NAME     PIC X(10) VALUE "Haiku".
       01 WS-COUNT    PIC 9(3) VALUE ZERO.
       01 WS-TOTAL    PIC 9(5)V99 COMP-3 VALUE 12.50.

       PROCEDURE DIVISION.
       MAIN-PARAGRAPH.
           PERFORM VARYING WS-COUNT FROM 1 BY 1 UNTIL WS-COUNT > 3
               DISPLAY "Hello, " WS-NAME "! (greeting number "
                   WS-COUNT ")"
           END-PERFORM
           IF WS-COUNT = 4
               MOVE SPACES TO WS-NAME
           END-IF
           STOP RUN.
