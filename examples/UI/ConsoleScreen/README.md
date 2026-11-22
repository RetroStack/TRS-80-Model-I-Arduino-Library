# ConsoleScreen Examples

`ConsoleScreen` is a `ContentScreen` that is also an Arduino `Print`: `print()` and `println()` write text into its content area, line after line, in the color and size set for it. A class derived from it writes its first text in `_executeOnce()`, which is called once shortly after the screen has opened.

The console does not scroll. Text fills one page; what happens when the page is full depends on the paging mode:

| Mode | A full page |
| --- | --- |
| `PAGING_WAIT_BOTH` (the default) | Waits for its timeout (5 seconds unless set) or a button |
| `PAGING_WAIT_TIMEOUT` | Waits for its timeout; only RIGHT turns it sooner |
| `PAGING_WAIT_BUTTON` | Waits for a button |
| `PAGING_AUTO_CLEAR` | Stays until more text arrives and is then cleared without waiting |

While a page waits, a prompt at the bottom of the screen says so and `print()` does not return.

## Sketches

| Sketch | What it shows |
| --- | --- |
| [SimpleConsole](SimpleConsole/README.md) | A console that prints a status line every three seconds and answers each button with a line of its own. |
| [ComprehensiveConsole](ComprehensiveConsole/README.md) | Seven modes of output on one console, with two paging modes, tabs, a background color and auto-forward. |

## Controls

These are the controls of every `ConsoleScreen`. A sketch can add its own in `actionTaken()`, as both sketches here do.

| Hint | Input | Action |
| --- | --- | --- |
| `[<] Pause` | LEFT | Holds the timeout of a page that waits; the prompt then reads "Paused" |
| `[>] Next` | RIGHT | Turns a page that waits |
| `[Any] Next` | any button | Turns a page that waits for a button. The prompt shows this hint in `PAGING_WAIT_BUTTON`; in `PAGING_WAIT_BOTH` every button but LEFT turns the page as well |
| `[M] Back` | MENU | Goes to the back screen. The hint is shown only where one was set with `setBackScreen()` |

With `setAutoForward()` the console sends itself a MENU press when the delay after `_executeOnce()` has passed. The progress bar shows the delay running, and any button before its end cancels it.

## See Also

- [ConsoleScreen reference](../../../docs/ConsoleScreen.md)
- [LoggerScreen examples](../LoggerScreen/README.md): a console that formats log lines
- [UI examples](../README.md)
