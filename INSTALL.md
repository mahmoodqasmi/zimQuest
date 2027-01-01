# Building and installing zimQuest

These instructions cover the C implementation in this repository.

## Dependencies

### FreeBSD

Install the build and runtime prerequisites:

```sh
sudo pkg update
sudo pkg install cmake pkgconf gtk3 webkit2-gtk_41 kiwix-tools
```

`kiwix-tools` provides the `kiwix-serve` executable. The application checks for
it in `PATH` when the user opens an archive.

The FreeBSD package flavour `webkit2-gtk_41` provides the WebKitGTK 4.1 API.
The CMake project also supports WebKitGTK 4.0 on systems that do not provide
4.1.

Check the development modules and executable:

```sh
pkg-config --modversion gtk+-3.0
pkg-config --modversion gio-2.0
pkg-config --modversion webkit2gtk-4.1
command -v kiwix-serve
kiwix-serve --version
```

### Other Unix-like systems

Install the development packages for:

- GTK 3 (`gtk+-3.0`)
- GLib/GIO (`gio-2.0`)
- WebKitGTK (`webkit2gtk-4.1`, or `webkit2gtk-4.0`)
- CMake 3.16 or newer
- pkg-config / pkgconf
- Kiwix tools providing `kiwix-serve`

Package names vary by distribution. Use the development variants of GTK and
WebKitGTK packages, not only runtime libraries.

## Build with CMake

From the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
cd build/
cpack -G FREEBSD # This is to generate the pkg file if you choose to do so
```

Run from the build directory:

```sh
./zimQuest
```

Install to the configured prefix (default `/usr/local`):

```sh
sudo cmake --install build
```

To install under a temporary staging directory:

```sh
DESTDIR="$PWD/stage" cmake --install build
```

## Dependency check helper

Run:

```sh
./scripts/check-dependencies.sh
```

The script checks the GTK, GIO, WebKitGTK pkg-config module, and `kiwix-serve`
executable. It does not install packages.

## Build the technical documentation
If you wish to modify the accompanying documentation, a LaTeX installation 
with the packages used by `docs/zimQuest.tex` is required.
From the repository root:

```sh
cd docs
pdflatex zimQuest.tex

```

The second pass updates the table of contents and list of figures.

## FreeBSD package

The FreeBSD port template is in `packaging/freebsd/`. It declares the
application's runtime dependencies so that a package built through the Ports
framework records those dependencies in its package manifest. When the package
is installed from a configured repository, `pkg` resolves and installs missing
dependencies automatically.

Before the first port build, set the GitHub account and release tag in
`packaging/freebsd/Makefile` to match the published repository. See
`packaging/freebsd/README.md`.

## Troubleshooting

- If CMake cannot find a dependency, verify its pkg-config module with
  `pkg-config --modversion MODULE`.
- If zimQuest reports that `kiwix-serve` cannot be found, verify
  `command -v kiwix-serve` and ensure its directory is in `PATH`.
- If WebKitGTK 4.1 is unavailable, install the 4.0 development package. CMake
  checks for 4.1 first and then falls back to 4.0.
- ZIM archives are selected as local files. The application does not download
  archives.
