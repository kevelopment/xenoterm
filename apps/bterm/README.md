# Xenoterm

Xenoterm (command: `xeno`) is a fork of bterm, the terminal in [Blood](https://github.com/anomalyco/blood). The
source folder and namespace keep the name `bterm`, so upstream changes still merge.

Standalone interactive terminal application (`bterm.main`, `namespace bterm`) hosting
[`pkg/ui/terminal`](../../pkg/ui/terminal/) in native `pkg/ui` windows with multi-window,
multi-tab, and resizable split-pane layouts, TOML configuration with live hot-reload and
Ghostty import, 42 built-in themes, custom monospace font family and metric tuning, native
glass/opacity support, command palette, tabbed settings modal, close confirmations, optional
drop-down Quick Terminal with global hotkey, real monospace font measurement, clipboard
copy/paste (with configurable terminal-initiated clipboard write policy), IME preedit/cursor updates, accessibility
flushing and polite overlay announcements, `pkg/ui/desktop` (`ui.desktop.open_url`,
`ui.desktop.reveal_file` for local `LinkTarget.File` clicks and config reveal, and
`ui.desktop.notify` / `ui.desktop.dismiss_notification` for `OSC 9`, `OSC 777;notify`, and
single- and multi-chunk `OSC 99` notifications plus `p=close`), `OSC 9;4` progress strips and
`OSC 22` grid pointer shapes, shell integration (`OSC 133` prompt marks and `OSC 7` /
`9;9` CWD tracking, enabled by default via `shell_integration = true`), Kitty graphics and custom-glyph GPU media sync (`sync_gpu_media` /
`release_gpu_media`, animation deadline wakeups), double-width IME cursor sizing,
pending-submit present retries, post-exit status banners, and optional headless 2x PNG capture.

## Building & running

```sh
blood build --dev bterm.main -o /tmp/bterm
/tmp/bterm
/tmp/bterm --demo
/tmp/bterm --dir ~/code --dark
/tmp/bterm --config ~/.config/xenoterm/config.toml
/tmp/bterm --light --cmd "ls -la"
/tmp/bterm --ws ws://127.0.0.1:4096/api/pty/<id>/connect --allow-insecure --allow-private-ips
/tmp/bterm --demo --headless-mode splits --screenshot /tmp/bterm-splits.png
/tmp/bterm --demo --headless-mode settings --screenshot /tmp/bterm-settings.png
/tmp/bterm --demo --headless-mode palette --screenshot /tmp/bterm-palette.png
/tmp/bterm --version
```

### CLI flags

- `--demo` — Show the static ANSI/Unicode/vector showcase (interactive or `--screenshot`)
- `--ws <url>` — Attach to a remote `/api/pty` WebSocket URL (single-pane mode)
- `--auth-env <var>` — Read the HTTP `Authorization` header value from `<var>` (requires `--ws`)
- `--allow-insecure` — Allow cleartext `ws://` (and `http://` resize) with `--ws`
- `--allow-private-ips` — Allow loopback/private IP addresses with `--ws`
- `--cmd <command>` — Run a non-empty shell command instead of the default/login shell (empty exits `2`)
- `--dir <path>` — Start the shell in the given working directory
- `--config <path>` — Load and save TOML configuration at `<path>` (interactive and `--demo`; `--ws` and non-demo `--screenshot` read only `clipboard_write`)
- `--dark` / `--light` — Override the configured theme with Blood Dark or Blood Light
- `--cols <n>` / `--rows <n>` — Target column/row count (default `100`x`30`; interactive windows resize after font measurement)
- `--screenshot <path>` — Render one headless 2x PNG and exit
- `--headless-mode <m>` — Initial view for `--demo --screenshot`: `terminal`, `settings`, `palette`, or `splits`
- `-V`, `--version` — Print version (`xeno 0.1.4`) and exit
- `-h`, `--help` — Print usage and exit

## Module map

| File | Prefix | Role |
|---|---|---|
| `args.blood` | `dm_` | Pure CLI parser, `VERSION`, `--auth-env` validator/resolver, and local-reveal/shell helpers |
| `notif.blood` | `dm_` | Pure `OSC 9`/`777` normalization and chunked `OSC 99` notification reassembly buffer |
| `themes.blood` | `bt_` | Pure 42-theme catalog and `light:`/`dark:` resolver |
| `layout.blood` | `ly_` | Pure arena-backed split-tree and tab workspace state machine keyed by stable IDs |
| `hotkey.blood` | `hk_` | Shortcut recorder in Settings, and saving, releasing and restoring the global hotkey |
| `config.blood` | `cfg_` | Pure TOML config parser, comment-preserving editor, renderer, and Ghostty importer |
| `config_io.blood` | `cio_` | Filesystem persistence, atomic writes, change-polling reload, and Ghostty config discovery |
| `redact.blood` | `dm_` | Auth-header zeroization, stdio helpers, URL redaction, and HTTP/WS error formatting |
| `keymap.blood` | `km_` | Platform default bindings, user overrides, `HostEvent` matching, macOS hotkey mapping, and command-palette index/filter |
| `cli_cmds.blood` | `bt_` / `cli_` | Pure Ghostty-style `+` CLI info command parser and formatters (pending wiring into `args.blood`/`main.blood`) |
| `transport.blood` | `dm_` / `bt_` | Local PTY / remote WebSocket transport lifecycle, `OSC 7` CWD decoding, and shell-integration setup |
| `chrome.blood` | `bt_` / `ch_` | Pure declarative window chrome, tab bar, split view, command palette, settings modal, toasts, and confirm dialog |
| `inspector.blood` | `bt_insp_` | Pure Terminal Inspector snapshot model and overlay drawer (pending wiring into `main.blood`) |
| `worker.blood` | `dm_` / `bt_` | Single-pane threaded PTY worker (`dm_local_worker`) and multiplexed multi-pane PTY worker (`bt_mux_worker_main`) |
| `sidebar.blood` | `sb_` | Vertical tab list, conversation search, and notification badges |
| `rename.blood` | `rn_` | Renaming a tab in place, in the sidebar or the top bar |
| `tab_names.blood` | `tn_` | Automatic tab names and `xeno tab` |
| `tab_drag.blood` | `td_` | Dragging a tab to another place in the sidebar or the top bar |
| `context_menu.blood` | `cm_` | Right-click menus of tabs and terminals, and moving a tab to a new window |
| `drafts.blood` | `dr_` | Reads unsent text from an agent's input box and types it back |
| `attach.blood` | `at_` | Dropped files and pasted pictures as paths |
| `agents.blood` | `ag_` | Launcher entries, agent status, sleep and resume, saved tabs, and repository lookup |
| `sessions.blood` | `ss_` | Conversation index for Claude Code, omp, and pi |
| `main.blood` | `dm_` / `bt_` | `bterm.main` entry point, multi-window/tab/split app host (`bt_run_app`), and single-pane host (`dm_run_single`) |

## Notes & limitations

- **Routing (`bt_run_app` vs `dm_run_single`):** interactive local sessions and `--demo` (both
  interactive and `--screenshot`, with `--headless-mode`) run the full multi-window, multi-tab,
  split-pane host (`bt_run_app`) backed by a single multiplexed `std.sys.Poll` PTY worker on
  Linux, macOS, and Windows (ConPTY pipes poll on the worker thread with 2 ms active / 10 ms idle
  timeouts and wake the UI via `blood_ui_post_event`, with an automatic inline polling fallback on
  single-worker pools, failed `Poll` setup, or inline-executed forks). `--ws` (keeping strict remote lockout:
  `allow_local_reveal = false` and no local Kitty `t=f`/`t=t`/`t=s` transfers) and `--cmd --screenshot`
  (non-demo `--screenshot`) runs use the dedicated single-pane runner (`dm_run_single`), which
  reads only `clipboard_write` from `--config` (or the default config path) and ignores other
  config settings.
- **Sidebar & conversations:** tabs are listed in a sidebar (`vertical_tabs = true`,
  `sidebar_width = 240`, drag its edge to resize); `Cmd+B` switches back to the top tab bar.
  Double-click a tab, or press `Cmd+Shift+R` (`Ctrl+Shift+R` elsewhere, `rename_tab` in `[keys]`), to rename the active tab in
  place. Enter or a click elsewhere saves, Escape cancels, and an empty name brings the automatic title back.
  Drag a tab up or down, or sideways in the top bar, to move it; Escape cancels.
  Double-click empty space in the top bar to zoom the window, and again to restore it (macOS, following
  the "Double-click a window's title bar to" setting).
  Each row shows the agent (Claude, omp or pi), the folder and the branch.
  Settings > Appearance > Tab bar picks the top bar, a solid sidebar, or a glass one
  (`sidebar_glass = true`, macOS).
  Badges count notifications (bell, OSC 9/777/99, or an agent going from working to idle) in tabs
  you are not looking at, and the Dock icon shows the total. The search icon beside the window
  buttons, or `Cmd+Shift+F`, opens into a field (in a row below when the sidebar is narrow) that searches open tabs and
  saved Claude Code, omp and pi conversations by title, folder and the start of each typed prompt;
  Enter reopens one in a new tab. `xeno --index-sessions` refreshes the index in
  `~/Library/Caches/xenoterm/sessions.tsv` (`~/.cache/xenoterm` elsewhere) and never changes transcripts.
- **Right-click menus (macOS):** a right click or `Ctrl`+click on a tab offers renaming, splitting, moving, duplicating,
  sleeping and closing it, without switching to it first. A right click in a terminal offers the link under the pointer, copy,
  paste, select all, find, splits and closing the pane. A program that uses the mouse keeps the right click;
  hold `Shift` for the menu. Terminals keep running and drawing while a menu is open,
  and titles, notifications and clipboard writes go on. Only a pane whose program ended, and the question before
  a clipboard write, wait until the menu is closed.
- **Move to New Window:** in the tab menu, and as "Move Tab to New Window" in the palette (`move_tab_to_new_window` in `[keys]`,
  unbound by default) on every platform. Splits, scrollback, name, agent state and running programs move along.
- **Agents:** `Cmd+K` (`Ctrl+Shift+K` elsewhere) opens the launcher: start an installed agent in the
  current or a recent folder, start Claude Code in a new worktree, resume a conversation, or switch
  tabs. Clear Scrollback is on `Cmd+Shift+K` (`Ctrl+Alt+Shift+K`). A tab whose agent asks something
  shows "Needs you", and `Cmd+J` (`Ctrl+Shift+J`) goes to the next one. Claude Code reports questions
  through a hook that Xenoterm passes with `--settings` when it starts the session; your own settings
  are not changed. Sessions you start by hand, omp and pi only report working and idle.
  They are recognised when the agent is the program the shell itself started, not one behind a wrapper script.
- **Automatic tab names (macOS):** the first command that runs for about five seconds names its tab, so
  `caffeinate` or `npm run dev` stays readable after it ends and after a restart. A tab that has a name is never
  renamed this way. Agents, shells, `ssh`, `tmux`, `git` and pagers name nothing. Of the arguments only short plain
  words after commands such as `npm` or `docker` are used, because others can be secrets. "Reset Name" in the tab
  menu, or an empty name, lets the next long command name the tab. Turn it off in Settings > Behavior or with
  `auto_name_tabs = false`.
- **`xeno tab` (macOS):** programs and agents can label the tab they run in, and only that one:

  | Command | Does |
  |---|---|
  | `xeno tab name "Fix login"` | names the tab, unless you named it yourself |
  | `xeno tab status "Tests 3/8"` | shows a text under the name until the next prompt, command or the end of the agent |
  | `xeno tab attention "Which one?"` | shows "Needs you" with the text and notifies you |
  | `xeno tab clear` | removes what these commands set |

  The Claude Code, omp and pi sessions Xenoterm starts or resumes are told about it in a few lines, and Claude Code may
  run `xeno tab` without asking. For sessions you start by hand, add this to your `CLAUDE.md` or `AGENTS.md`:
  "In the Xeno terminal, `xeno tab name|status|attention <text>` labels this tab. Use it sparingly." The command
  leaves a file in `~/Library/Caches/xenoterm/tabs` and never writes to the terminal, so it cannot disturb what
  an agent draws. It does not work inside `tmux` or over `ssh`.
- **Text editing keys (macOS):** as in iTerm2's "natural text editing", at the shell prompt and in line editors:

  | Keys | Does | Sends |
  |---|---|---|
  | `Option+Left` / `Option+Right` | move by word | `ESC b` / `ESC f` |
  | `Option+Backspace` / `Option+Delete` | delete word back / forward | `ESC DEL` / `ESC d` |
  | `Cmd+Left` / `Cmd+Right` | start / end of line | `^A` / `^E` |
  | `Cmd+Backspace` / `Cmd+Delete` | delete to start / end of line (zsh: `Cmd+Backspace` deletes the whole line) | `^U` / `^K` |

  They are `text:` bindings, so `[keys]` can replace or `unbind` them. A program that turns on the kitty
  keyboard protocol gets the `Option` chords as real key reports. In the search field and the palette,
  `Option+Backspace` deletes a word and `Cmd+Backspace` clears.
- **Pictures & files (macOS):** drop files, screenshots or pictures on a pane, or paste them with `Cmd+V`. The pane gets
  their paths, which Claude Code and omp turn into attachments. Pictures without a file are saved in the temporary folder.
- **Close confirmations:** Xenoterm asks before closing anything with a running session, and every such prompt has
  a "Remember this choice" box. Closing with it ticked turns off that kind of prompt only:
  `confirm_close_tab = false` for tabs and panes, including the last one, which also closes its window;
  `confirm_quit = false` for `Cmd+Q`, Quit in the menu and closing a window directly. `confirm_close = false`
  turns every prompt off. All three are in Settings > Behavior.
- **Clipboard & paste prompts:** a program that wants to copy text has to be in the active tab of the focused window, and
  Xenoterm asks first. Pasting several lines asks as well. Both prompts have the same "Remember this choice" box, which
  sets `clipboard_write = "allow"` or `confirm_paste = false`; both are in Settings > Terminal. Pastes with control
  characters always ask.
- **Sleep & restore:** `Cmd+Shift+S` (`Ctrl+Shift+S`) stops an idle Claude Code, omp or pi session and
  keeps its tab; opening the tab resumes it. Text typed but not sent is typed back then.
  An agent that works, waits
  for an answer or still runs a command is left alone. Set `sleep_after_minutes` above 0
  to put idle background tabs to sleep automatically; one you started by hand that leaves its status mark
  out of the title only sleeps while it reports that it is idle, as Claude Code does. `restore_tabs = true` reopens the tabs of the last run from `tabs.tsv`
  next to the config file, with agents asleep until their tab is opened; split panes and unsent text come back too.
  An agent stays awake while its input box holds attachments or more text than it shows, because that cannot be kept.
- **Keep awake (macOS):** Settings > Behavior > Sleep, or `keep_awake = "working"` (while an agent works) or `"sessions"`
  (while an agent session is open) in `config.toml`; the default is `"never"`. An agent that waits for your answer does
  not count as working, a sleeping one never counts, and it ends one minute after the last activity. The display may still
  turn off. Closing the lid still puts a laptop to sleep, unless an external display is connected and the Mac has mains
  power. The Sleep menu item and an empty battery still work too.
- **Quick Terminal hotkey:** record it on macOS in Settings > Behavior > Global shortcut: click the shortcut and press
  the new one (Esc cancels, Backspace turns it off). It needs `⌃`, `⌥` or `⌘`, except for F1 to F20. A shortcut that
  Xenoterm or macOS already uses is refused and the old one stays. macOS does not tell whether another app uses
  it. In `config.toml` it is `quick_terminal_hotkey = "opt+grave"`. Its key names mean positions on a US keyboard,
  whatever the layout: `grave` is left of `1` there and beside the left Shift on ISO keyboards, whose key left of `1` is
  `section`. Settings shows what the key types on your layout. On other platforms Settings offers a few presets.
- **Appearance:** `appearance = "light" | "dark" | "system"` picks which half of
  `theme = "light:<name>,dark:<name>"` is used. `system` follows macOS and counts as dark elsewhere.
- **Configuration & hot-reload:** by default `bterm` loads and saves its TOML config at
  `$XDG_CONFIG_HOME/xenoterm/config.toml` or `~/.config/xenoterm/config.toml` (`%APPDATA%\xenoterm\config.toml`
  on Windows), or the path passed to `--config`. Interactive edits in Settings persist via
  comment-preserving atomic updates (`cio_save_field`), and external edits are polled every
  500 ms (every second when nothing happens). Headless `--demo --screenshot` runs without `--config` use `cfg_default()` for
  deterministic output.
- **Shell integration:** enabled by default (`shell_integration = true`; disable in Settings or
  `config.toml`). Stages hooks for Zsh, Bash, and Fish under the user cache directory (skipped when
  `HOME` is unset or empty) for `OSC 133` prompt marks and `OSC 7` / `9;9` CWD tracking.
- **Bold and italic:** the real faces of the regular font's own family, SF Mono by default. A family
  without one keeps its nearest face. A face with another advance is placed cell by cell.
- **Sizing (`--cols` / `--rows`):** interactive windows open hidden at an initial estimate,
  bind configured fonts, and call `Window.set_logical_size` once after measuring real monospace
  font metrics (applying `font_size`, `line_height`, `cell_width`, `padding_x`, and `padding_y`)
  so the PTY grid matches the requested dimensions. On macOS, windows use `tabbed: true` so
  `Cmd+W` is delivered to the app as `EV_KEY` to close panes/tabs instead of closing the window.
  On Windows, `bterm` links with `/SUBSYSTEM:WINDOWS` (attaching to the parent console only for
  `--help`, `--version`, parse and fatal startup errors, and `--screenshot` when stdio is not redirected), reserves a
  40 pt unified titlebar clear of the 138 pt host caption buttons with `HTCLIENT` cutouts for tabs
  and actions, and registers global Quick Terminal hotkeys via Win32 virtual key codes.
  `package.blood` embeds the multi-size `assets/bterm.ico` icon and `VERSIONINFO` metadata
  (`Xenoterm`) via `Package.windows`.
- **Exit behavior:** in the multi-pane host, a pane whose child exits with status `0` closes
  automatically (closing its tab if last, its window if last, and exiting when no windows remain).
  Non-zero exits keep the pane open with an inline status banner until `Enter`, `Space`, or the
  close-pane shortcut. When started with `--cmd <command>` and that initial command exits on its
  own (interactive or headless `--screenshot`), `bterm` propagates its exit code (`128 + signal`
  for signals `1..=127`, `1` for unknown or out-of-range non-zero codes) once closed; screenshot
  write failures exit `1`, and killing a still-running command on close or settle exits `0`.
- **Remote resize & auth (`--ws`):** on initial connect and debounced resize, `bterm` sends a
  best-effort 250 ms HTTP `PUT /api/pty/:ptyID` (when `pty_update_url_from_ws` matches) sharing
  `--allow-insecure` / `--allow-private-ips`. Pass `--auth-env <var>` to forward the exact HTTP
  `Authorization` header value from `<var>` on both the WebSocket upgrade handshake and HTTP
  resize requests; `bterm` rejects invalid names, unset/empty values, leading/trailing whitespace,
  and control bytes without printing the name or value, and best-effort zeroizes its own copy on
  close/error. For `wss://` sessions and `https://` resize requests, `bterm.main` currently provides
  `tls.Unaudited`, the unaudited pure-Blood TLS 1.3 backend (not for production), rather than an
  audited TLS backend.
- **Password prompts, emoji icons & profiling:** local PTY sessions sample `line_mode()` every
  50 ms and enable `PaneState.set_password_input(true)` only for `LineMode.CanonicalNoEcho`.
  Color emoji `IconKind.Emoji` runs are gated on `Window.has_cap(ui.CAP_ICONS)`. In single-pane
  mode, set `BLOOD_BTERM_TRACE=1` (every 60 frames) or `<N>` (`2..1000`) for frame-pacing stats.
- **Screenshots (`--screenshot <path>`):** `--demo` renders and captures immediately (supporting
  `terminal`, `settings`, `palette`, and `splits`). For all other modes, `dm_run_single` polls
  the transport for up to 500 ms (2 s on Windows) until visible output settles for 80 ms or the
  session exits (extending while a DEC 2026 synchronized-output hold awaits publication or media
  syncs), drains up to 16 GPU media sync rounds, captures, and exits without appending the exit
  banner.
