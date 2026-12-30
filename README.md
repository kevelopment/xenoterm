<img src="apps/bterm/assets/icon.png" width="96" alt="">

# Xenoterm

A light terminal for working with coding agents: search past sessions and reopen them with Enter, see which agent
needs you, and let idle agents sleep until you return. The command is `xeno`.

![Three layered Xenoterm windows: a coding session with the glass sidebar, the launcher, and the Appearance settings.](docs/screenshots/splash.webp)

Xenoterm is a fork of bterm, the terminal in [Blood](https://github.com/anomalyco/blood). It is experimental.

## Download

[Xenoterm 0.1.0 for macOS](https://github.com/kevelopment/xenoterm/releases/download/v0.1.0/Xenoterm-0.1.0.dmg), an early
version for Apple silicon and Intel, macOS 15 or later. Open the disk image and drag Xenoterm to Applications.

It is not signed with an Apple developer certificate, so macOS blocks the first start. Try to open it once, then choose
**Open Anyway** under System Settings > Privacy & Security. All versions are on the
[releases page](https://github.com/kevelopment/xenoterm/releases).

## Demo

![Four scenes: an agent asks for an answer and its tab is opened, an idle agent goes to sleep and another resumes with its unsent text, the launcher starts Claude Code in a new worktree, and a search finds a closed session and reopens it.](docs/demo.webp)

Rendered by the app itself, with made-up projects and conversations.

## Screenshots

The sidebar shows which agents are working, idle, asleep or waiting for you:

![A Xenoterm window with a glass sidebar. Its tabs show agents that are working, idle, asleep or waiting for an answer, beside a coding session in split panes.](docs/screenshots/hero.webp)

`Cmd+K` starts an agent, opens a worktree, resumes a past conversation or switches tabs:

![The launcher with "atlas" typed. It lists agents to start, a new worktree, an open tab and past conversations.](docs/screenshots/launcher.webp)

One theme for light and one for dark, following the system:

![The Appearance settings set to System, with a light and a dark theme picked, a preview, and the sidebar and opacity options.](docs/screenshots/settings.webp)

The projects and conversations shown are made up.

## What it adds to bterm

bterm already brings splits, 42 themes, a drop-down Quick Terminal, glass, Ghostty config import, Kitty graphics and
desktop notifications. Xenoterm adds what you need to run several coding agents at once:

- **Search past sessions:** `Cmd+Shift+F` finds closed Claude Code, omp and pi sessions from all your folders at once,
  by title, folder or the start of what you typed. Enter reopens one in a new tab, in its own folder.
- **Sidebar:** each tab shows its agent, folder and branch. Drag tabs to rearrange them,
  rename them, or move them to a new window.
- **Agent status:** working, idle, asleep or "Needs you". `Cmd+J` goes to the next agent that waits for an answer.
- **Sleep:** stops idle agents and resumes them when you open their tab, with the text you had not sent yet.
- **Launcher:** starts agents, also in a new worktree, and resumes past conversations.
- **Restore:** brings back tabs, splits and agents after a restart.
- **On macOS:** drop files or paste pictures into a pane, move and delete by word and line as in iTerm2, right-click
  menus, any shortcut for the Quick Terminal, and one theme each for light and dark mode.

The agent features support Claude Code, omp and pi. "Needs you" works for Claude Code sessions started from the
launcher. Linux and Windows are untested.

## Build

You need macOS with the Xcode tools and [Blood](https://github.com/anomalyco/blood) v0.0.28.

```sh
bash apps/bterm/scripts/package-mac.sh --dev --out target/xenoterm-dev   # builds Xenoterm Dev.app there
blood test apps/bterm/   # runs the tests
```

Without `--dev` you get the release app. `--universal --dmg` builds it for Apple silicon and Intel and packs it as a
disk image. If `blood` is not in your `PATH`, add `--blood ~/.blood/bin/blood`.
Features, keys and settings are in [apps/bterm](apps/bterm/README.md).

## Layout

- `apps/bterm`: the app. It keeps the upstream name so that upstream changes still apply.
- `pkg`: the Blood packages it needs, with a few changes of our own in `pkg/ui`.
- `tools/sync.sh <tag>`: brings in the changes of a newer Blood release. `tools/upstream` holds the current one.

## License

MIT, see [LICENSE](LICENSE) and [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).
