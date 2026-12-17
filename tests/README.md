# Testing checklist

There is not yet an automated test suite. The following manual checks describe
the behaviours contributors should verify after changes.

## Build checks

- [ ] CMake configures from a clean build directory.
- [ ] The project compiles without warnings on the tested compiler.
- [ ] Installation places the executable, desktop entry, and icon under the
      configured prefix.
- [ ] The dependency-check script reports the installed modules correctly.

## Application checks

- [ ] The application opens and displays its main window.
- [ ] The Open ZIM chooser accepts one local `.zim` file.
- [ ] The Open ZIM chooser accepts multiple local `.zim` files.
- [ ] Cancelling the chooser leaves the current session unchanged.
- [ ] Missing `kiwix-serve` produces a useful status message.
- [ ] A valid archive starts `kiwix-serve` on loopback.
- [ ] The embedded browser loads the local reader page after readiness succeeds.
- [ ] Back, Forward, Home, and Reload behave as expected.
- [ ] Selecting another archive stops/replaces the previous server.
- [ ] Startup failure and timeout are reported.
- [ ] Unexpected server termination is reported.
- [ ] Closing the application stops the child server.

## Platform coverage

Record the operating system version, architecture, GTK version, WebKitGTK
module/version, Kiwix tools version, compiler, and CMake version for each test
environment.
