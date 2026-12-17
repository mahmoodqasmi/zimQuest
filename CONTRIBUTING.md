# Contributing to zimQuest

Thank you for considering a contribution.

zimQuest is intentionally a small, understandable GTK frontend around
`kiwix-serve`. Contributions should preserve that focused scope unless a
larger architectural change is clearly justified.

## Before changing code

1. Read `README.md` and `docs/zimQuest.tex`.
2. Review the current process lifecycle and state handling in `src/main.c`.
3. Check whether a proposed change affects FreeBSD packaging or the WebKitGTK
   4.0/4.1 compatibility path.
4. Keep the documentation in sync with observable application behaviour.

## Development expectations

- Use the existing C11 and GTK 3 approach unless a change is proposed explicitly.
- Keep compiler warnings enabled.
- Avoid shell command construction; pass process arguments as separate values.
- Keep server access bound to loopback unless there is a documented security
  design change.
- Handle GLib sources, subprocesses, and GObject references carefully.
- Do not claim cross-platform support without testing on the relevant platform.
- Add or update manual test cases for changes to archive selection, startup,
  navigation, server failure, replacement, and shutdown.

## Build and check

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
./scripts/check-dependencies.sh
```

See `tests/README.md` for the current manual test checklist.

## Pull requests

Please include:

- A short description of the change and its motivation.
- The platform and dependency versions used for testing.
- Build output or test results where relevant.
- Documentation updates for changed behaviour.
- Any known limitations or follow-up work.

By contributing, you agree that your contributions are provided under the
project's MIT License.
