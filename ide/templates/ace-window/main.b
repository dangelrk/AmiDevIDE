REM @NAME@ -- an ACE BASIC program with a window and a menu.
REM
REM Started from the AmiDevIDE template "ace-window": a window on the
REM Workbench screen, a menu with About and Quit, the close gadget, and a
REM click in the window draws a dot. Events arrive through ON MENU and
REM ON WINDOW; SLEEP waits for the next one without using the CPU.

DEFINT a-z

finished = 0

WINDOW 1,"@NAME@",(40,30)-(440,230),31
MENU 1,0,1,"Project"
MENU 1,1,1,"About...","?"
MENU 1,2,1,"Quit","Q"

ON MENU GOSUB handle_menu
MENU ON
ON WINDOW GOSUB handle_window
WINDOW ON
ON MOUSE GOSUB handle_mouse
MOUSE ON

LOCATE 2,2
PRINT "Hello, Amiga!"
LOCATE 4,2
PRINT "Click into the window, or use the menu."

REPEAT
  SLEEP
UNTIL finished

MENU CLEAR
WINDOW CLOSE 1
STOP

handle_menu:
  IF MENU(0) = 1 THEN
    IF MENU(1) = 1 THEN dummy = MSGBOX("@NAME@ 1.0 - made with AmiDevIDE","OK")
    IF MENU(1) = 2 THEN finished = 1
  END IF
RETURN

handle_window:
  finished = 1
RETURN

handle_mouse:
  PSET (MOUSE(1),MOUSE(2)),2
RETURN
