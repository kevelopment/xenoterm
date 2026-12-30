<img src="apps/bterm/assets/icon.png" width="96" alt="">

# Xenoterm

A light terminal for working with coding agents: vertical tabs with agent status and notifications, a launcher for
agents, worktrees and past conversations, and idle agents that sleep until you return. The command is `xeno`.

![Three layered Xenoterm windows: a coding session with the glass sidebar, the launcher, and the Appearance settings.](docs/screenshots/splash.webp)

Xenoterm is a fork of bterm, the terminal in [Blood](https://github.com/anomalyco/blood). It is experimental.

## Screenshots

The sidebar shows which agents are working, idle, asleep or waiting for you:

![A Xenoterm window with a glass sidebar. Its tabs show agents that are working, idle, asleep or waiting for an answer, beside a coding session in split panes.](docs/screenshots/hero.webp)

`Cmd+K` starts an agent, opens a worktree, resumes a past conversation or switches tabs:

![The launcher with "atlas" typed. It lists agents to start, a new worktree, an open tab and past conversations.](docs/screenshots/launcher.webp)

One theme for light and one for dark, following the system:

![The Appearance settings set to System, with a light and a dark theme picked, a preview, and the sidebar and opacity options.](docs/screenshots/settings.webp)

The projects and conversations shown are made up.

## Build

You need macOS with the Xcode tools and [Blood](https://github.com/anomalyco/blood) v0.0.28.

```sh
bash apps/bterm/scripts/package-mac.sh --dev --out target/xenoterm-dev   # builds Xenoterm Dev.app there
blood test apps/bterm/   # runs the tests
```

Without `--dev` you get the release app. If `blood` is not in your `PATH`, add `--blood ~/.blood/bin/blood`.
Features, keys and settings are in [apps/bterm](apps/bterm/README.md).

## Layout

- `apps/bterm`: the app. It keeps the upstream name so that upstream changes still apply.
- `pkg`: the Blood packages it needs, with a few changes of our own in `pkg/ui`.
- `tools/sync.sh <tag>`: brings in the changes of a newer Blood release. `tools/upstream` holds the current one.

## License

MIT, see [LICENSE](LICENSE) and [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).
