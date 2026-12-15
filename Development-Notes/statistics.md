# Statistics in OS84

> **OS84 0.10.0-0.2-st2 | CR-00012**  
> A more direct HP48-style statistical workflow on the SwissMicros DM32.

Statistical analysis should progress naturally from entering observations to inspecting their properties, fitting a model and plotting the result. OS84 reorganizes the existing STAT menu around that sequence, adds direct access to important statistical quantities, corrects regression selection and integrates statistical graphs with retained plotting.

## What's changed

| Area | Previous interface (hd3) | st2 |
|---|---|---|
| Multicolumn entry | Supply a vector for each observation | First row establishes width; subsequent rows can be entered as ordinary stack values. Σ+ also commits a completed vector directly. |
| Descriptive statistics | Related operations distributed across shifts/pages | Core summaries and all five selected-column sums together on page 1 |
| Statistical notation | Names such as StdDev, PopSDev, ΣSize, Corr | Familiar s, σ, n, r, x̄,ȳ and prediction hats |
| Model fitting | Select a model, calculate coefficients, retrieve an equation | Select a model and receive one fitted expression ready for >EQ |
| BestFit | Comparison of signed correlations could favor a weaker negative fit | Select the eligible model with the largest absolute fitted-coordinate correlation |
| Plotting | Statistical plotting used a separate direct-drawing path | Direct Scatter, FitPlot and JoinPts use retained plot entries and independent marker/curve styles |
| Advanced operations | Some required the command catalog or other menus | 45 functions exposed across three STAT pages; all 35 former menu actions retained |

## Three pages, organized by purpose

Open **STAT** with yellow shift + ÷. F6 advances to the next page; yellow F6 returns to the previous page. The tables follow the physical softkey rows: blue above yellow above unshifted. Blue F6 remains unused.

### Page 1 — Descriptive statistics

| Shift | F1 | F2 | F3 | F4 | F5 | F6 |
|---|---|---|---|---|---|---|
| Blue | Σx² | Σy² | Min | Max | Σxy | — |
| Yellow | Σx | Σy | s | σ | ClrΣ | ◀ |
| Normal | Σ+ | Σ− | n | x̄,ȳ | Med | ▶ |

### Page 2 — Regression and statistical plots

| Shift | F1 | F2 | F3 | F4 | F5 | F6 |
|---|---|---|---|---|---|---|
| Blue | Scatter | FitPlot | Equation | m | b | — |
| Yellow | r | x̂ | ŷ | sCOV | σCOV | ◀ |
| Normal | LinFit | LogFit | ExpFit | PwrFit | BestFit | ▶ |

### Page 3 — Data management and additional analysis

| Shift | F1 | F2 | F3 | F4 | F5 | F6 |
|---|---|---|---|---|---|---|
| Blue | RawΣ | Bins | JoinPts | Prob | Plot | — |
| Yellow | s² | σ² | R² | Cols | Coeffs | ◀ |
| Normal | StoΣ | RclΣ | Σ | XCol | YCol | ▶ |

## Softkey naming changes

| Earlier label(s) | Current label(s) | Meaning |
|---|---|---|
| Σ- | Σ− | Remove last observation |
| Total | Σ | Columnwise totals |
| ΣSize | n | Number of observations |
| Mean, Median | x̄,ȳ, Med | Columnwise mean and median |
| StdDev, PopSDev | s, σ | Sample and population standard deviation |
| MinΣ, MaxΣ | Min, Max | Columnwise extrema |
| ΣX, ΣY, ΣXY, ΣX², ΣY² | Σx, Σy, Σxy, Σx², Σy² | Selected-column sums |
| LR, ΣLine | Coeffs, Equation | Coefficient pair and fitted expression |
| PredX, PredY | x̂, ŷ | Predictions |
| Corr | r | Correlation |
| PopVar, PCovar | σ², σCOV | Population variance and covariance |
| Proba | Prob | Probability submenu |

Ten additional direct actions occupy the available STAT positions: **s², sCOV, R², Scatter, FitPlot, JoinPts, Cols, m, b and RawΣ**. Some expose previously available native commands; others are new statistical commands. No original STAT action has been removed.

## Softkey reference

The following descriptions apply to interactive STAT softkeys. Existing command names and programmed RPL behavior are retained separately where a menu action has an enhanced interactive workflow.

### Page 1

| Softkey | Operation |
|---|---|
| Σ+ | Append an observation. The first scalar or vector establishes the number of columns; subsequent rows can use a vector or that number of ordinary stack values. |
| Σ− | Remove the last observation and return it to the stack. |
| n | Number of observations (rows). |
| x̄,ȳ | Mean of every original data column. The static label also serves single-column and multicolumn datasets. |
| Med | Columnwise median. |
| Σx, Σy | Sums of the selected independent and dependent columns. |
| s, σ | Sample and population standard deviation, respectively. |
| ClrΣ | Clear statistics data and restore the interactive fit/column defaults (linear, X=1, Y=2). |
| Σx², Σy² | Sums of squares of the selected columns. |
| Min, Max | Columnwise minima and maxima. |
| Σxy | Sum of products of paired selected-column values. |

### Page 2

| Softkey | Operation |
|---|---|
| LinFit | Fit a linear model and return its expression. |
| LogFit | Fit a logarithmic model and return its expression. |
| ExpFit | Fit an exponential model and return its expression. |
| PwrFit | Fit a power model and return its expression. |
| BestFit | Select the eligible model with the largest absolute fitted-coordinate correlation; return its expression. |
| r | Pearson correlation on the selected model's fitted coordinates. |
| x̂ | Enter a y-value, then press x̂ to estimate the corresponding x-value from the fitted model. |
| ŷ | Enter an x-value, then press ŷ to estimate the corresponding y-value. |
| sCOV, σCOV | Sample and population covariance of the selected columns on the fitted coordinates. |
| Scatter | Plot the selected columns as disconnected markers with automatic axis ranges. |
| FitPlot | Plot the selected observations and freshly fitted regression curve together. |
| Equation | Refit the selected model and return its fitted expression. |
| m, b | Retrieve the two model coefficients individually (linear slope and intercept; see nonlinear meanings below). |

### Page 3

| Softkey | Operation |
|---|---|
| StoΣ | Store an array as the statistics dataset; restore the interactive fit/column defaults. |
| RclΣ | Recall the stored statistics dataset to the stack. |
| Σ | Sum every original data column. |
| XCol, YCol | Select the independent and dependent columns using 1-based column numbers. |
| s², σ² | Sample and population variance for the original data columns. |
| R² | Squared correlation on the selected model's fitted coordinates. |
| Cols | Set X and Y together: `1 ENTER 3 Cols`, for example. |
| Coeffs | Calculate and return the two tagged regression coefficients rather than the expression. |
| RawΣ | Select raw-coordinate calculation for the five selected-column sums rather than the current fit's transformed coordinates. |
| Bins | Enter lower edge, bin width and number of bins; return a frequency matrix and a two-element outlier-count array. |
| JoinPts | Plot selected observations connected in entry order. |
| Prob | Open the probability menu. |
| Plot | Open the plotting menu. |

## Enter data without repeated vector notation

For paired observations (1,2), (2,3), (3,5), (4,4), (5,6), start with an empty statistics dataset (ClrΣ). Enter the first row as a vector. Press the STAT Σ+ softkey directly while the completed vector is in the editor; a separate ENTER is unnecessary. Then enter subsequent observations in column order:

```text
[1 2]      Σ+
 2 ENTER 3 Σ+
 3 ENTER 5 Σ+
 4 ENTER 4 Σ+
 5 ENTER 6 Σ+
```

Σ+ registers the observation immediately. For three or more columns, enter that many values in order. Vectors of the established width are still accepted. A single-column dataset can start with an ordinary number.

Expected reference results for this example:

| Quantity | Result |
|---|---:|
| n | 5 |
| Mean | [3, 4] |
| Sample standard deviations | [1.58113883, 1.58113883] |
| Population standard deviations | [1.41421356, 1.41421356] |
| Sample covariance | 2.25 |
| Population covariance | 1.8 |
| Linear r | 0.9 |
| Linear R² | 0.81 |

## Fit an equation directly

On STAT page 2, LinFit returns an expression equivalent to `0.9*x+1.3` for the paired data above. The expression is ready to store into EQ using the existing >EQ operation. It is not necessary to retrieve LR coefficients or convert separate stack levels. The model selection is recorded, but EQ is not overwritten automatically. Equation retrieves the fitted expression again; Coeffs, m and b remain available when only coefficients are wanted.

| Model | Fitted expression | Domain required for fitting |
|---|---|---|
| Linear | m x + b | Nonconstant predictor |
| Logarithmic | m ln(x) + b | x > 0 |
| Exponential | b exp(m x) | y > 0 |
| Power | b xᵐ | x > 0 and y > 0 |

The nonlinear b coefficient is a model parameter, not always a geometric y-intercept. Direct interactive fits convert local coefficient copies for the returned expression while preserving the stored coefficient values and numeric settings. Integer coefficients may remain integers. Displayed precision follows the normal calculator settings. Programmed model selectors and LR preserve their historical roles.

### Correcting BestFit for negative correlation

The HP 48SX Owner's Manual, chapter 21, provides a multicolumn CPI/PPI/unemployment example. With CPI as x and unemployment as y, the independent mathematical reference values are:

| Model | Signed r | R² (fitted coordinates) |
|---|---:|---:|
| Linear | −0.356694 | 0.127231 |
| Logarithmic | −0.336065 | 0.112940 |
| **Exponential** | **−0.398126** | **0.158504** |
| Power | −0.378984 | 0.143629 |

Selecting the numerically greatest *signed* correlation favors logarithmic regression in this case. OS84 compares correlation magnitudes (equivalently r²), so the exponential model wins. Its fitted expression is approximately `8.7202174726*exp(-0.0284297989*x)`. Invalid logarithm domains are excluded from BestFit selection.

For transformed regression, r, R² and covariance are evaluated on the fitted coordinates: logarithmic/power models use ln(x), exponential/power models use ln(y). Thus exponential and power R² are not the original-y-scale residual coefficient of determination. RawΣ controls the five selected-column sums only; the ordinary column summaries use the original observations. Sample variance/covariance use n−1; population versions use n.

## Retained statistical plotting

**Scatter** produces visible, disconnected markers. **FitPlot** plots both the data and the fitted curve on shared automatically selected axes. **JoinPts** connects observations in entry order. These operations do not replace EQ or change the global line-width setting.

Statistical entries participate in the retained plotting mechanism already used for ordinary equations. For example, display Scatter, store a fitted Equation in EQ and use the ordinary Plot → Draw operation. The regression curve can be displayed alongside the original observations. Changing axis ranges and drawing again rescales retained entries together. ClrPlot (yellow shift + BACKSPACE, then yellow F1) clears retained plots without changing the current menu, EQ or stack.

## Engineering and verification

CR-00012 reuses the native statistics data structures, shared centered moments and retained plot renderer. It adds direct access to existing statistical operations and four additional statistical command identities, preserves earlier command IDs, and uses native menu geometry and shift highlighting. The corrective st2 changes preserve the mathematical and plotting implementation exercised in st1. No separate plotting engine, global font replacement or automatic EQ assignment is introduced.

The owner reported successful physical DM32 checks of the corrected negative-correlation BestFit, r/R², scatter, fitted-equation overlays, shared-axis rescaling and ClrPlot during st1 evaluation. The revised st2 STAT workflow has received owner approval for source publication. This is a source evaluation, not comprehensive hardware or saved-program regression certification.

Native version `0.10.0-0.2-st2`, matching build IDs 42/42. Verified same-ELF PG5/QSPI, CRC, build-ID and archived distribution integrity. The measured combined size is 1,113,344 bytes (+4,040 (+0.364%) versus hd3; -57,528 (-4.913%) versus original DB48X v0.10.0). hd3 toolchain and pins match; st1 toolchain and pins match Full native runtime and physical regression coverage remain open.

## References

- [HP 48SX Owner's Manual, Volume I](https://literature.hpcalc.org/items/378), chapter 21, Statistical Analysis.
- [HP 48G/GX User's Guide](https://www.hp.com/ctg/Manual/c00442262.pdf), chapter 21.
- [HP 48G Examples in Math Education](https://literature.hpcalc.org/community/hp48g-mathed-part1.pdf#page=51), chapter 9.
- [NIST/SEMATECH e-Handbook of Statistical Methods](https://www.itl.nist.gov/div898/handbook/eda/section4/eda4.htm), regression and statistical analysis.
- [Firmware size and optimization](firmware-size.md) · [Persistent plotting](plotting.md) · [Changelog](../CHANGELOG.md)
