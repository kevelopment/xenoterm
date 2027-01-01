<img src="apps/bterm/assets/icon.png" width="96" alt="">

# Xenoterm

A light terminal for working with coding agents: search past sessions and reopen them with Enter, see which agent
needs you, and let idle agents sleep until you return. The command is `xeno`.

![Three layered Xenoterm windows: a coding session with the glass sidebar, the launcher, and the Appearance settings.](docs/screenshots/splash.webp)

Xenoterm builds on bterm, the terminal that comes with the [Blood](https://github.com/anomalyco/blood) language. The
terminal itself is their work; Xenoterm adds the parts for coding agents ([what exactly](#what-it-adds-to-bterm)). It is
experimental.

## Why another terminal?

I wanted one terminal that looks modern, stays light and knows about coding agents:

- **Light:** in the class of [Ghostty](https://ghostty.org), which set the bar.
- **Vertical tabs built in:** a sidebar that shows each tab's agent, folder and branch.
- **Made for agents:** search past sessions, see who needs you, and let idle agents sleep.
- **Modern looks:** a glass sidebar, 42 themes, and separate themes for light and dark mode.

| | Xenoterm | Ghostty | iTerm |
|---|---|---|---|
| Startup | 0.17 s | 0.23 s | 0.50 s |
| Memory, 10 tabs with full scrollback, idle | 77 MB | 291 MB | 379 MB |
| CPU while an agent is working | 6.6% | 6.8% | 27% |
| Print 30 MB of colored text | 0.14 s | 0.14 s | 2.37 s |

Ten idle Claude Code sessions used about 650 MB. With nine of them asleep, it was about 70 MB.

Measured on one Mac (M5 Pro). [All numbers and the method](docs/benchmarks.md).

Ghostty inspired much of this project and was the yardstick for all the tuning. After all of it, printing speed
and CPU use with a working agent are a tie, and Ghostty still needs a little less memory at its peak. Xenoterm uses less
when idle because it gives window images and freed scrollback back to macOS. That a young language gets this close says a
lot about Blood, and that it gets no further says a lot about how good Ghostty is.

## Install

### Download

An early version for macOS 15 or later, on Apple silicon and Intel.

1. Download [Xenoterm-0.1.3.dmg](https://github.com/kevelopment/xenoterm/releases/download/v0.1.3/Xenoterm-0.1.3.dmg) and
   [its checksum](https://github.com/kevelopment/xenoterm/releases/download/v0.1.3/Xenoterm-0.1.3.dmg.sha256) into the same
   folder.
2. Check that the file is intact. This must print `Xenoterm-0.1.3.dmg: OK`:

   ```sh
   cd ~/Downloads && shasum -a 256 -c Xenoterm-0.1.3.dmg.sha256
   ```

3. Open the disk image and drag Xenoterm to Applications.
4. Open Xenoterm. macOS blocks it the first time, because it is not signed with an Apple developer certificate.
5. Choose **Open Anyway** under System Settings > Privacy & Security.

The checksum shows that the download is complete and unchanged, not who made it. If you would rather not trust a finished
app, build it yourself. All versions are on the [releases page](https://github.com/kevelopment/xenoterm/releases).

### Build from source

You need a Mac with Apple silicon, macOS 15 or later, the Xcode command line tools (`xcode-select --install`) and
[Blood](https://github.com/anomalyco/blood) v0.0.30, which its own page shows how to install.

```sh
git clone https://github.com/kevelopment/xenoterm.git
cd xenoterm
bash apps/bterm/scripts/package-mac.sh --install --blood ~/.blood/bin/blood
```

This puts Xenoterm in your Applications folder and replaces one that is already there. An app you built yourself opens
without the macOS warning. To update, run `git pull` and the last command again.

## Demo

![Four scenes: an agent asks for an answer and its tab is opened, an idle agent goes to sleep and another resumes with its unsent text, the launcher starts Claude Code in a new worktree, and a search finds a closed session and reopens it.](docs/demo.gif)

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
- **Tab names:** a command that keeps running names its tab, and agents can name theirs, show progress or call you
  with `xeno tab` ([details](apps/bterm/README.md)).
- **Sleep:** stops idle agents and resumes them when you open their tab, with the text you had not sent yet.
- **Launcher:** starts agents, also in a new worktree, and resumes past conversations.
- **Restore:** brings back tabs, splits and agents after a restart.
- **On macOS:** drop files or paste pictures into a pane, move and delete by word and line as in iTerm2, right-click
  menus, any shortcut for the Quick Terminal, and one theme each for light and dark mode.

The agent features support Claude Code, omp and pi. "Needs you" works for Claude Code sessions started from the
launcher. Linux and Windows are untested.

## Development

```sh
bash apps/bterm/scripts/package-mac.sh --dev --out target/xenoterm-dev   # builds Xenoterm Dev.app there
blood test apps/bterm/   # runs the tests
```

Without `--dev` you get the release app. `--universal --dmg` builds it for Apple silicon and Intel and packs it as a
disk image with a checksum. If `blood` is not in your `PATH`, add `--blood ~/.blood/bin/blood`.
Features, keys and settings are in [apps/bterm](apps/bterm/README.md).

## Layout

- `apps/bterm`: the app. It keeps the upstream name so that upstream changes still apply.
- `pkg`: the Blood packages it needs, with a few changes of our own.
- `tools/sync.sh <tag>`: brings in the changes of a newer Blood release. `tools/upstream` holds the current one.

## Bugs and ideas

Open an [issue](https://github.com/kevelopment/xenoterm/issues), and include your macOS version and Mac model for bugs.
Report security problems [privately](SECURITY.md).

## Thanks

- [Blood](https://github.com/anomalyco/blood) and its terminal bterm, by Anomaly: the base of everything here.
- [Ghostty](https://ghostty.org), by Mitchell Hashimoto and contributors: the inspiration, and proof of how fast and
  light a native terminal can be.

## License

MIT, see [LICENSE](LICENSE) and [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md). The app carries both in
`Contents/Resources`.
