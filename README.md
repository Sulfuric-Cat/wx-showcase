# wxWidgets Showcase

[![Build](https://github.com/Sulfuric-Cat/wx-showcase/actions/workflows/build.yml/badge.svg)](https://github.com/Sulfuric-Cat/wx-showcase/actions/workflows/build.yml)

> [!NOTE]
> **This is a personal self-study project.** I made it to learn wxWidgets,
> CMake and related tools. It is not actively developed or maintained, it is
> not a product, and issues or pull requests may not get a response. You are
> welcome to read it or reuse parts of it, but please don't rely on it.

A tour of [wxWidgets](https://www.wxwidgets.org) **3.4.0** in one C++17
application: 64 pages, each demonstrating one area of the library with working,
commented code, in a main window with a searchable navigation tree and an event
log.

![The wxGraphicsContext page](docs/images/main-window.png)

- [Building](#building)
- [Running](#running)
- [Project layout](#project-layout)
- [Dependencies](#dependencies)
- [The pages](#the-pages)
- [Adding a page](#adding-a-page)
- [Status and limitations](#status-and-limitations)

## Building

You need CMake 3.28 or later, a C++17 compiler and Ninja (or Visual Studio).
wxWidgets, GLFW and Catch2 are downloaded and built automatically when they are
not installed, so the first build takes a while (around ten minutes).

### Linux

Install the libraries wxWidgets builds on; for Debian/Ubuntu:

```bash
sudo apt install build-essential cmake ninja-build libgtk-3-dev libgl1-mesa-dev libglu1-mesa-dev libegl1-mesa-dev libwebkit2gtk-4.1-dev libgstreamer1.0-dev libgstreamer-plugins-base1.0-dev libcurl4-openssl-dev libsecret-1-dev libnotify-dev libxtst-dev gettext
```

Only `libgtk-3-dev` is indispensable: without WebKit, GStreamer or OpenGL the
corresponding pages turn into placeholders saying what is missing.

```bash
cmake --preset release
```

```bash
cmake --build --preset release
```

```bash
build/release/bin/wxshowcase
```

### Windows, Visual Studio 2026 with clang

Install the *Desktop development with C++* workload with the *C++ Clang tools
for Windows* component. Use the clang-cl that comes with it: the standard
library of Visual Studio 2026 rejects older versions of Clang, so a separately
installed LLVM that comes first on `PATH` can make the build fail with
"error STL1000: Unexpected compiler version". Then either

- open the folder in Visual Studio and choose the **Ninja + clang-cl** preset, or
- generate a solution using the ClangCL toolset from a developer command prompt:

```bash
cmake --preset vs2026-clangcl
```

```bash
cmake --build --preset vs2026-clangcl-release
```

or build with Ninja and `clang-cl`:

```bash
cmake --preset clang-cl-release
```

```bash
cmake --build --preset clang-cl-release
```

The executable is in `build\<preset>\bin` (in a `Release` or `Debug`
subdirectory for the Visual Studio generator), next to a copy of `data`.

### macOS

The `debug` and `release` presets work with the Xcode command line tools and
Ninja. The GLFW page is disabled there (see [Dependencies](#dependencies)).

### Options

| Variable | Default | Meaning |
| --- | --- | --- |
| `WXSHOWCASE_WXWIDGETS_PROVIDER` | `AUTO` | `AUTO`: use an installed wxWidgets 3.4, else download it. `SYSTEM`: require an installed one. `FETCH`: always download. |
| `WXSHOWCASE_WXWIDGETS_VERSION` | `3.4.0` | Version to look for or download. |
| `WXSHOWCASE_USE_GLFW` | `ON` (`OFF` on macOS) | Build the page showing a GLFW window. |
| `WXSHOWCASE_BUILD_TESTS` | `ON` | Build the unit tests. |
| `WXSHOWCASE_WARNINGS_AS_ERRORS` | `OFF` | Treat warnings in this project's code as errors. |

Options of wxWidgets itself can be given too, for instance
`-DwxUSE_LIBLZMA=ON` to enable LZMA streams or `-DwxBUILD_SHARED=ON` to link
it dynamically. To use a wxWidgets you built and installed yourself, pass
`-DCMAKE_PREFIX_PATH=<its prefix>`.

### Tests

```bash
ctest --preset release
```

### Continuous integration

`.github/workflows/build.yml` builds the project on every push and pull request:
on Linux with GCC, on x64 and arm64 (followed by the unit tests and a `--tour` of all pages under
a virtual display), on Windows with MSVC and with clang-cl, and on macOS with
Apple Clang (each followed by the unit tests).

Each run also packages the program for Linux (x64 and arm64), Windows and macOS;
the packages can be downloaded from the run's page under *Artifacts* for 30 days.

### Releases

Pushing a version tag publishes a GitHub release with those packages attached,
once all the builds have passed:

```bash
git tag v1.0.0
```

```bash
git push origin v1.0.0
```

The packages are not installers: unpack and run `wxshowcase` (Linux),
`wxshowcase.exe` (Windows) or `wxshowcase.app` (macOS). Linux needs the GTK,
WebKitGTK and GStreamer runtime libraries, Windows the Visual C++
Redistributable, and the macOS application is not signed.

## Running

```
Usage: wxshowcase [-h] [--verbose] [-l] [-p <str>] [-a <str>] [-L <str>] [--tour <str>]
  -h, --help               show this help message
  --verbose                generate verbose log messages
  -l, --list-pages         print the names of all demo pages and exit
  -p, --page=<str>         open this page (title or unique prefix) at start-up
  -a, --appearance=<str>   use the 'system', 'light' or 'dark' appearance
  -L, --lang=<str>         user interface language, e.g. 'fr' or 'de'
  --tour=<str>             visit every page, saving screenshots to this directory
                           where possible, and exit
```

`--tour` is an unattended smoke test: it shows every page in turn, prints one
line per page on the standard output and reports failed wxWidgets assertions on
the standard error stream instead of in a dialog.

In the program, **Ctrl+K** searches the pages by title, description or class
name; **Ctrl+PgUp/PgDn** go to the previous and next page; the panes can be
dragged around, and the layout is remembered.

## Project layout

The tree follows the [Pitchfork layout](https://github.com/vector-of-bool/pitchfork):

```
wx-showcase/
├── CMakeLists.txt          project settings; includes the dependency modules
├── CMakePresets.json       configure/build/test presets (Ninja, VS 2026, clang-cl)
├── cmake/                  one module per build dependency (see below)
│   ├── WxWidgets.cmake
│   ├── Glad.cmake
│   ├── Glfw.cmake
│   ├── Gettext.cmake
│   └── Catch2.cmake
├── src/                    source code, headers next to their sources
│   ├── CMakeLists.txt
│   └── wxshowcase/         one directory per namespace
│       ├── core/           wxshowcase::core, the page registry (no GUI, unit tested)
│       ├── ui/             wxshowcase::ui, what the pages share: base class, registration
│       ├── app/            wxshowcase::app, application object, main frame, Windows resources
│       └── pages/          the demo pages, one .cpp file each, grouped by category
├── tests/                  unit tests (Catch2)
├── data/                   files used at run time: XRC, HTML, help book, images, translations
├── external/               third-party code kept in the tree: the generated glad loader
├── tools/                  scripts for maintainers (regenerating glad)
├── docs/                   documentation assets
└── build/                  build trees (not under version control)
```

Headers and sources live together in `src/` (Pitchfork's *merged* placement):
this is an application, there is no public `include/` directory to install.
Include paths start at `src/`, e.g. `#include "wxshowcase/ui/demo_page.hpp"`.

## Dependencies

Each file in `cmake/` takes care of exactly one dependency: it finds or fetches
it, and exposes it to the rest of the build as a target in the `deps::`
namespace. `CMakeLists.txt` files only ever link `deps::` targets, so how a
dependency is obtained can change without touching them.

| Module | Dependency | Needed | Obtained | Provides |
| --- | --- | --- | --- | --- |
| `WxWidgets.cmake` | wxWidgets 3.4 | always | installed CMake package, else release tarball built with `FetchContent` | `deps::wxwidgets`, `deps::wxbase` |
| `Glad.cmake` | glad2 OpenGL loader | OpenGL pages | generated sources in `external/glad` (regenerate with `tools/generate-glad.sh`) | `deps::glad` |
| `Glfw.cmake` | GLFW 3.5 | GLFW page | installed package, else release archive built with `FetchContent` | `deps::glfw` |
| `Gettext.cmake` | GNU gettext (`msgfmt`) | optional, build time | found on the system | `wxshowcase_compile_catalog()` |
| `Catch2.cmake` | Catch2 3 | tests | installed package, else fetched with `FetchContent` | `deps::catch2` |

OpenGL itself is not a build dependency of this project: wxWidgets links it for
`wxGLCanvas`, and glad opens the system's OpenGL library at run time.

Where GLFW fits in: `wxGLCanvas` is the wxWidgets way of getting an OpenGL
surface and needs no GLFW. The *OpenGL (GLFW window)* page shows the other
combination, a GLFW window driven by the wxWidgets event loop, with both pages
rendering the same scene through glad. On macOS that page is off by default
because GLFW and wxWidgets would both install an application delegate.

Without `msgfmt` the program builds and runs, but the *Internationalisation*
page has no catalogs to switch between.

## The pages

| Category | Pages |
| --- | --- |
| Controls | Buttons · Text · Choices and lists · Sliders, gauges and spin controls · Pickers · Static and informational · File browsing controls |
| Containers & Layout | Sizers · Book controls · Splitters and scrolling |
| Lists, Trees & Grids | wxListCtrl · wxTreeCtrl and wxTreeListCtrl · wxDataViewCtrl · wxGrid · wxPropertyGrid · Virtual and HTML list boxes |
| Dialogs | Messages, progress and notifications · Entry and choice dialogs · Common dialogs · Custom dialogs and validators · Printing |
| Graphics | Device contexts (wxDC) · wxGraphicsContext · Images and bitmaps · Interactive canvas · wxArtProvider · Fonts and colours · wxRendererNative · OpenGL (wxGLCanvas) · OpenGL (GLFW window) |
| Frameworks | wxAUI docking · Ribbon · Code editor (wxStyledTextCtrl) · Rich text (wxRichTextCtrl) · HTML and help · Web view · Audio and video · XML resources (XRC) · Document/view and MDI |
| Events & Input | Event handling · Keyboard · Mouse and cursors · Clipboard and drag and drop · Timers, idle time and automation · Menus, toolbars, status bar |
| Windows & Desktop | Top-level windows · Tooltips and popups · Appearance, dark mode, high DPI · Displays · Desktop integration · Configuration and persistence |
| Base (non-GUI) | Strings, Unicode and regular expressions · Dates and times · Files and paths · Streams and archives · Variants, containers and RTTI · XML · System information · Logging and debugging · Internationalisation · Processes |
| Threads & Network | Threads · Sockets · Web requests |

Additions of the 3.3/3.4 series that are shown include `wxApp::SetAppearance()`
and dark mode queries, `wxInfoBar::ShowMessageFor()` and `ShowCloseButton()`,
pinned and locked `wxAuiNotebook` tabs, `wxOverlayDC`, `wxXmlParseError`,
`wxWebRequestSync`, `wxUIActionSimulator::MouseWheel()`,
`wxFileName::MakeValidName()` and `CreateTempDirName()`, and
`wxColourDatabase::GetAllNames()`.

## Adding a page

Create a `.cpp` file below `src/wxshowcase/pages/<category>/` and list it in
`src/CMakeLists.txt`. That is all: pages register themselves.

```cpp
#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/log.h>

namespace {

using namespace wxshowcase;

class HelloPage : public ui::DemoPage {
public:
    explicit HelloPage(wxWindow* parent) : DemoPage(parent)
    {
        auto* section = AddSection("A section", wxHORIZONTAL);
        section->Add(ui::ActionButton(Box(section), "Say hello",
                                      [] { wxLogMessage("Hello!"); }),
                     ui::Cell());
    }
};

WXSHOWCASE_PAGE(HelloPage, core::category::kControls, 80, "Hello",
                "What the page shows, in a sentence.", "wxButton");

}  // namespace
```

`ui::DemoPage` is a scrollable panel with titled sections; a page can equally
derive from `wxPanel` or any other window class. Narrow string literals must be
ASCII; write other characters as `L"é"`.

## Status and limitations

What was checked for this version, on Ubuntu 24.04 (GTK 3, X11) with GCC 13:

- the project configures and builds from scratch with the `release` preset,
  fetching wxWidgets 3.4.0, GLFW 3.5.1 and Catch2 3.16.1, and also in a debug
  build with wxWidgets assertions enabled;
- the unit tests pass;
- `--tour` visits all 64 pages without a failed assertion or a toolkit warning,
  and every page was looked at; the secondary windows (doc/view frame, menu and
  toolbar frame, validator dialog, property sheet, wizard, preferences, GLFW
  window) were opened, and the actions of the streams, files, processes,
  threads, sockets, logging, XRC and event pages were run;
- the sources also pass a clang 18 syntax check with `-Wall -Wextra -Wpedantic`;
- the whole project cross-compiles and links for Windows with MinGW-w64
  (wxMSW 3.4.0, with `-DwxUSE_WEBVIEW_EDGE=OFF`), without warnings in its own
  code. The resulting program was not run.

What was **not** checked:

- The Visual Studio 2026 / clang-cl build and the macOS build were not run.
  The MinGW build shows that the code and the CMake files work against the
  Windows port of wxWidgets, but not that the MSVC-style flags, the manifest
  handling in `src/CMakeLists.txt` or the presets are right: expect to fix
  small things on first contact.
- The dark appearance: `--appearance dark` had no visible effect in the
  headless test environment, which has no dark theme to switch to.
- Pages that need a network, a sound device, a printer or desktop services
  (notifications, notification area, secret store) were only seen in their
  initial state.

Known limits of the program itself:

- "Every feature" of a library this size is not literally achievable. Not
  covered: wxIPC/DDE, `wxFTP` and the legacy `wxHTTP`/`wxURL`, joysticks,
  `wxAccessible`, Windows-only classes (OLE automation, ActiveX, registry,
  taskbar jump lists), macOS-only ones, the Chromium web view backend, the
  ribbon's customisation hooks and most of the less common control styles.
- On GTK the program cannot take screenshots itself (File > Save Screenshot and
  `--tour` say so): `wxScreenDC` reads a cached copy of the screen there.
- `--list-pages` needs a display on Linux, like the rest of the program.
- Some pages depend on the desktop: notifications, the notification area icon,
  window transparency, the secret store and simulated input need the
  corresponding services, and several of them do not work under Wayland.
