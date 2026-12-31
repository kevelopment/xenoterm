# Benchmarks

Reference numbers for Xenoterm, Ghostty and iTerm. Lower is better everywhere.

## Baseline: 30 December 2026

| | Xenoterm 0.1.0 | Ghostty 1.4.0 | iTerm 3.7.11 |
|---|---|---|---|
| Startup until the shell runs | 0.16 s | 0.23 s | 0.50 s |
| Memory, 1 tab | 165 MB | 176 MB | 218 MB |
| Memory, 10 tabs | 68 MB (1) | 272 MB | 259 MB |
| Memory, 10 tabs with full scrollback | 320 MB | 291 MB | 379 MB |
| Memory, 1 tab after printing 270 MB | 213 MB | 181 MB | 256 MB |
| Peak memory while printing | 213 MB | 192 MB | 506 MB |
| CPU idle, 1 tab | 0.7% | 0.3% | 1.4% |
| CPU idle, 10 tabs | 0.34% | 0.36% | 7.05% |
| CPU with an agent-like stream | 6.5% | 6.8% | 27% |
| Print 60 MB of plain text | 0.41 s | 0.21 s | 0.55 s |
| Print 30 MB of colored text | 0.18 s | 0.14 s | 2.37 s |

(1) Lower than with one tab because macOS had released about 90 MB of graphics memory by then. The
trigger is not known, so don't quote this number on its own.

Sleeping agents, one run: 10 idle Claude Code sessions used about 700 MB in total, and 62 MB with 9
of them asleep.

## After the first round of improvements: 31 December 2026

Same setup, method and visible windows as the baseline, three runs each, all with the window in front.
Only Xenoterm was measured again; the Ghostty and iTerm columns are the baseline numbers.

| | Xenoterm before | Xenoterm now | Ghostty 1.4.0 | iTerm 3.7.11 |
|---|---|---|---|---|
| Startup until the shell runs | 0.16 s | 0.17 s | 0.23 s | 0.50 s |
| Memory, 1 tab (1) | 165 MB | **52 MB** | 176 MB | 218 MB |
| Memory, 10 tabs | 68 MB | **48 MB** | 272 MB | 259 MB |
| Memory, 10 tabs with full scrollback | 320 MB | **77 MB** | 291 MB | 379 MB |
| Memory, 1 tab after printing 270 MB | 213 MB | **69 MB** | 181 MB | 256 MB |
| Peak memory while printing | 213 MB | 203 MB | **192 MB** | 506 MB |
| CPU idle, 1 tab (2) | 0.7% | 0.26% | 0.3% | 1.4% |
| CPU idle, 10 tabs | 0.34% | **0.08%** | 0.36% | 7.05% |
| CPU with an agent-like stream | 6.5% | 6.6% | 6.8% | 27% |
| Print 60 MB of plain text | 0.41 s | 0.22 s | 0.21 s | 0.55 s |
| Print 30 MB of colored text | 0.18 s | 0.14 s | 0.14 s | 2.37 s |

(1) After about 15 seconds without input. In the first seconds, while the cursor blinks, Xenoterm uses
162 MB and Ghostty 179 MB. With the display off, Xenoterm needs about 29 MB more, because macOS then
keeps two more window images.

(2) Measured from 5 to 15 seconds after launch, so the cursor blinks for part of it. Once it stops,
Xenoterm uses 0.06%. The others were not measured that late.

What changed:

- The cursor stops blinking after 10 seconds without input or output instead of 60. Every frame makes
  the graphics driver keep about 90 MB for another second or two, so a blinking cursor held on to it.
- Window images that are not on screen are released after 2 seconds without a new frame.
- Freed scrollback goes back to macOS. It used to stay with the app after it was compressed.
- Reading output waits a few microseconds for more before going to sleep.
- The periodic checks run once a second instead of up to 20 times when nothing happens.

## Sleeping agents: 31 December 2026

Three runs of ten idle Claude Code 2.1 sessions each, measured just before and after nine of them were put to sleep. This
is the memory of the agents alone, without the terminal.

| | Run 1 | Run 2 | Run 3 | Median |
|---|---|---|---|---|
| 10 awake | 653 MB | 632 MB | 648 MB | **648 MB** |
| 1 awake, 9 asleep | 72 MB | 62 MB | 69 MB | **69 MB** |

The sessions were as small as they get: one short answer from Haiku and no MCP servers. Xenoterm ran without a visible
window, and all three runs at the same time. The app itself used about 45 MB.

## Setup

- MacBook with Apple M5 Pro, 64 GB, macOS 27.2, on AC power.
- Menlo 13, 120 × 40 cells, 10,000 lines of scrollback, otherwise default settings.
- Xenoterm is commit `5e4009f` for the baseline and `49ad9ed` for the second table, plus a small hook
  that opens extra tabs at launch.
- Each value is the median of the valid runs. Runs where the window was not in front were dropped,
  which leaves two runs for Ghostty's single-tab numbers.

## Method

- **Memory** is the physical footprint, the number Activity Monitor shows. iTerm includes its server
  process. Shells and agents are not counted, except in the sleep test.
- **CPU** is user plus system time of the terminal over 10 seconds, as a share of one core.
- **Agent-like stream** redraws a status line 30 times a second and prints two lines five times a
  second.
- **Printing** ends when the terminal answers a cursor position request sent after the last byte.
- **Full scrollback** is 12,000 lines in each tab.

## Limits

Some numbers can't drop much further, whatever the terminal does:

- macOS hands terminal output over about 1 KB at a time. A simple program that reads the same output
  and throws it away needs 0.17 s for the plain text and 0.10 s for the colored text at best.
- The graphics driver takes about 90 MB as soon as anything is drawn, even in an empty test program, and
  gives it back about two seconds after the last frame.
- Drawing 30 empty frames a second costs about 1.6% CPU.
- An empty window of this size that shows one color needs 58 MB while the display is off, where Xenoterm
  needs 79 MB. With the display on, that is an estimated 30 MB (from a smaller window) against 51 MB.
- `/usr/bin/login` alone takes about 40 ms, and zsh 3 ms, before macOS app launch time.
