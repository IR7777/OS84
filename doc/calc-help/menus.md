# Menus

Menus display at the bottom of the screen, and can be activated using the keys
on the top row of the calculator. Menus can refer to other menus. The calculator
keeps a history of the menus you visited previously, and you can return to an
earlier menu with the `BackMenu` function.


Here are the main menus in DB48X, in alphabetical order.

## MainMenu

Open MAIN with the blue shift plane and the gear key (A). The standard
three-row menu is arranged as follows:

* Unshifted F1–F6: Help, Math, Prog, Plot, Solve, Modes.
* Yellow F1–F6: Cat, Real, Matrix, Symb, Stack, UI.
* Blue F1–F6: Lib, Eqns, Const, Time, I/O, Chars.

For the full hierarchy and exact positions, see MainMenu Reference.


## MathMenu

Open MTH (E) without shift. The standard menu has:

* Unshifted: Real, Cmplx, Trig, Powers, Matrix, Ranges.
* Yellow: Hyper, Proba, Stats, Solver, Const, Eqns.
* Blue: Signal, Bases, Angles, Poly, Symb, Frac.

See MathMenu Reference for the full menu tree.

## VariablesMenu

The variables menu, accessed using the _VAR_ key, displays the variables in the
current directory. It shows three rows for each variable:

* The primary function [evaluates the variable](#VariablesMenuExecute)
* The first shifted function [recalls the variable](#VariablesMenuRecall)
* The second shifted function [stores in the variable](#VariablesMenuStore)

## VariablesMenuExecute

Hitting the primary function in the [Vars menu](#VariablesMenu) evaluates the
corresponding variable.

## VariablesMenuRecall

Hitting the first shifted function in the [Vars menu](#VariablesMenu) will
[recall](#Recall) the corresponding variable on the stack.

## VariablesMenuStore

Hitting the second shifted function in the [Vars menu](#VariablesMenu) will
[store](#Store) the top of stack in the corresponding variable.


## ToolsMenu

The `ToolsMenu` invokes a context-dependent menu adapted to the top level of the
stack.


## LastMenu

The `LastMenu` function (🟨 _A_), returns back in the history of past visited menus. The history contains up to 8 entries.
