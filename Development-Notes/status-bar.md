# Adaptive status bar and directory navigation

OS84 restores a native HP48-style directory-path display without requiring an RPL program to run in the background.

## Setup → Status bar → Directory path

- **Off:** date and time appear only when enabled; battery and native annunciators remain. When date, time and directory are disabled, no fallback DB50X name is displayed.
- **Line:** date, time and the current directory share one row when they fit. Otherwise a second row displays the directory path.
- **Header:** the directory replaces date and time; native battery and annunciators remain.
- In two-line mode only completely fitting ordinary stack rows are shown. The underlying stack is unchanged. Native fonts remain unchanged.
- Long paths are bounded to the available pixel width; a truncated path preserves its trailing portion. Navigation updates the path automatically.

## Programmable Header retired

- The status bar no longer automatically finds, evaluates or periodically refreshes inherited `Header` objects.
- The retired `Header` and `CustomHeaderRefresh` controls are not exposed in menus or the command catalog. Legacy parser spellings, object storage and setting IDs remain for compatibility with saved states and programs.
- No automatic deletion or migration of saved objects is performed. Ordinary RPL display commands remain available.

The hd3 candidate received positive physical DM32 feedback. Formal regression verification remains open. The combined net cost of the header improvements is 1,768 bytes compared with hw3. See [measured firmware sizes](firmware-size.md).
