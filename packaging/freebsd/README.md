# FreeBSD port 

This directory contains a FreeBSD Ports-framework template for building a
zimQuest package.

## Runtime dependency declarations

- `LIB_DEPENDS` on `libwebkit2gtk-4.1.so` selects the WebKitGTK 4.1 package
  flavour and records it as a shared-library runtime dependency.
- `USE_GNOME=gtk30` declares the GTK 3 dependency.
- `RUN_DEPENDS` on `kiwix-tools` ensures `kiwix-serve` is installed.

GIO is provided by GLib, which is part of the GTK dependency chain. CMake and
pkgconf are build tools and are not required to remain installed merely to run
the application.

When a package is built through the Ports framework, these dependency
relationships are recorded in the package metadata. Installing that package
from a configured repository with `pkg install` causes pkg to resolve and
install any missing dependencies automatically.

## Before building

The supplied ZIP did not include a public repository URL or release tag. Before
using this template, update these fields in `Makefile`:

- `MAINTAINER`
- `WWW`
- `GH_ACCOUNT`
- `GH_TAGNAME` if the published tag is not `v0.2.0`

The port expects the source repository to contain the root `CMakeLists.txt`,
`src/`, `assets/`, `packaging/zimquest.desktop`, and `LICENSE`.

## Build locally

After updating the repository metadata and making the source available through
the configured GitHub release/tag:

```sh
cd packaging/freebsd
make makesum
make package
```

The Ports framework resolves build and runtime dependencies from the local
Ports tree and creates a package. Test package installation on a clean FreeBSD
system or VM:

```sh
pkg install ./work/pkg/zimquest-X.0.pkg #where X represents the version number you downloaded
```

The exact generated package path can vary with the Ports framework version;
use `find work -name '*.pkg'` if needed.

## Repository submission

This is a project-local port template, not yet a committed port in the official
FreeBSD Ports Collection. A package built from it can be installed locally.
For installation through the standard FreeBSD package repositories, the port
must be submitted to and accepted into the Ports Collection, or the project
must publish its own pkg repository.
