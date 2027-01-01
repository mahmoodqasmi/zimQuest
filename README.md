# <img src="assets/icons/icon.png" alt="zimQuest" width="75"> zimQuest

**zimQuest** is a GTK 3 desktop application for FreeBSD and GhostBSD that lets you open and browse local 
[ZIM archives](https://www.openzim.org/) within an embedded WebKitGTK view without 
the need to run backend services separately.  You can use it to browse downloaded 
ZIM files, such as complete copies of 
[Wikipedia Compendia](https://lb.download.kiwix.org/zim/wikipedia/), without an 
internet connection.

![zimQuest Screenshot](assets/images/zimQuest_screenshot.png)

Since this application uses GTK 3, GLib/GIO, and WebKitGTK APIs which may also be available on other 
Unix-like systems including OpenBSD, it is portable to those operating systems as well.

## What it does

- Opens one or more local `.zim` archives using a GTK file chooser.
- Locates the external `kiwix-serve` executable through `PATH`.
- Starts `kiwix-serve` bound to `127.0.0.1`.
- Chooses an available TCP port and checks the local HTTP endpoint for readiness.
- Displays the served content in an embedded WebKitGTK browser.
- Provides Open ZIM, Back, Forward, Home, Reload, and About controls.
- Monitors the child process and stops it when the application closes or a new
  archive selection replaces the current server.
- Passes archive paths as individual process arguments rather than constructing
  a shell command.

zimQuest is an interface and process-orchestration layer. It does **not** parse
ZIM files or implement the HTTP server itself; those responsibilities belong to
Kiwix.

## Architecture

| Component | Responsibility |
|---|---|
| GTK 3 | Main window, file chooser, controls, status label |
| WebKitGTK | Embedded browser view |
| GLib/GIO | Main-loop integration, subprocess management, socket-based readiness check |
| kiwix-serve | Serves the selected ZIM archive(s) over localhost |

The application links to GTK 3, GIO, and WebKitGTK. It invokes `kiwix-serve` as
an external executable; it does not link directly to `libkiwix` or `libzim`.

## Repository layout

```text
zimQuest/
├── CMakeLists.txt
├── README.md
├── INSTALL.md
├── CONTRIBUTING.md
├── CHANGELOG.md
├── LICENSE
├── src/
│   └── main.c
│   └── zimQuestReleaseInformation.h
├── assets/
│   └── zimquest.gresource.xml
│   └── icons/
│       └── icon.png
│   └── images/
│       └── zimQuest_screenshot.png
├── docs/
│   ├── zimQuest.tex
│   └── zimQuest.pdf
├── packaging/
│   ├── zimquest.desktop
│   └── freebsd/
│       ├── Makefile
│       ├── pkg-descr
│       └── README.md
├── scripts/
│   └── check-dependencies.sh
└── tests/
    └── README.md
```

## Quick start

See [INSTALL.md](INSTALL.md) for dependencies and build instructions.

On FreeBSD, the runtime dependencies are resolved by the FreeBSD package
framework when zimQuest is installed from a package built using the included
port template. The runtime requirements include GTK 3, the selected WebKitGTK
flavour, and `kiwix-tools` (which supplies `kiwix-serve`).

## Documentation

The technical documentation source is in `docs/zimQuest.tex` with accompanying 
PDF copy, which outlines the entire call-flow as well as invocation. Additional 
changes may be considered in the future so as to more accurately reflect the 
source-code.

## Current limitations and implementation notes

- The application currently targets GTK 3.
- The CMake build prefers WebKitGTK 4.1 and falls back to WebKitGTK 4.0.
- The FreeBSD port template currently targets the WebKitGTK 4.1 flavour.
- The selected port is discovered by briefly binding a temporary socket to
  localhost, reading the assigned port, and closing that socket before
  `kiwix-serve` binds it. There is a small time-of-check/time-of-use race; the
  application retries startup failures.
- The server's standard output is silenced. More detailed diagnostics could be
  exposed in a future version.
- A successful readiness check requires an HTTP 200 response from `/`.
- Unexpected server termination while browsing is reported to the user; the
  application does not currently implement automatic recovery from every
  unexpected-exit scenario.
- The application has not been verified on every supported FreeBSD release or
  on every other operating system. Contributors should test on their target
  platform and document the results.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md). Contributions that improve portability,
diagnostics, lifecycle handling, accessibility, and automated testing are
welcome.

## License

zimQuest is distributed under the MIT License. See [LICENSE](LICENSE).
