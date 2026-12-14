# Persistent Plotting — Plot Hold and Clear Plot

[OS84 overview](../README.md) · Evaluation `0.10.0-0.2-hw3` · 2026-12-14

## What changed

- **Plot Hold:** successive PLOT > Draw operations retain distinct plotted equations on the same graph. No need to combine expressions into a single equation.
- **Dynamic rescaling:** changing Xrange or Yrange and drawing again redraws retained curves on common axes rather than leaving incompatible scales on screen.
- **Independent clearing:** clearing the stack does not clear retained plots.
- **Clear Plot (`ClrPlot`):** clears the retained curves in the background, without opening a blank graphics screen or switching the current display.
- **Preserved settings:** ClrPlot leaves EQ, plot settings, stored variables, the stack and separate user graphics intact. The next Draw starts a fresh canvas using the current EQ.
- **Simplified menus:** the PLOT menu contains Draw, Xrange, Yrange, Types and Options. Unimplemented Auto, Graph and Conic entries are removed from these menus.

## Example

1. Select `'X^2+5'` as EQ using `→EQ` and choose PLOT > Draw.
2. Return to the stack, select `'2*X'` as EQ and choose Draw again. The new curve overlays the first.
3. Change the X or Y range and choose Draw. Both retained equations are redrawn on the same coordinate system.
4. Execute CLR > ClrPlot. The current stack/menu display remains in place.
5. Select `'X+3'` as EQ and choose Draw. Only the new curve is plotted.

Plot Hold describes the retained behavior of the ordinary Draw workflow; it is not a separate toggle or a replacement for direct stack-driven plotting commands.

Ordinary overlay, rescaling and clearing have received positive preliminary DM32 feedback. Clearing from within an actively executing plot program remains an open regression case.
