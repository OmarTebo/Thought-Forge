# thoughtforge

a **local-first, offline obsidian-like markdown editor** written in c++17 and qt 6.

---

## features

- **dual-pane layout** — editor on the left, live preview on the right
- **obsidian-style linking** — `[[note]]` and `![[image]]` syntax
- **latex math rendering** — inline `$...$` and block `$$...$$` math via microtex (no webengine, no javascript)
- **offline-first** — no internet, no accounts, no cloud; your vault stays on your machine
- **zettelkasten navigation** — sidebar file browser with sort by name or modified date
- **windows native** — built with msys2/ucrt64 qt6, ships as a standalone executable

---

## build requirements

- **windows 10/11**
- **msys2** with ucrt64 environment
- **qt 6.10+** (qt6-base)
- **cmake 3.16+**
- **mingw-w64 ucrt64 gcc**

### install build dependencies

```bash
# in msys2 ucrt64 terminal
pacman -S mingw-w64-ucrt-x86_64-qt6-base mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-tinyxml2
```

### clone and build

```bash
git clone https://github.com/omartebo/thought-forge.git
cd thought-forge
cmake -b build -g "minGW makefiles" -DCMAKE_CXX_COMPILER=D:/Software/msys2/ucrt64/bin/g++.exe
cmake --build build
```

### deploy

```bash
# create release folder
mkdir release
cp build/thoughtforge.exe release/

# deploy qt runtime
D:/Software/msys2/ucrt64/bin/windeployqt.exe --release --compiler-runtime --no-translations --no-opengl-sw release/thoughtforge.exe

# copy mingw runtime
cp D:/Software/msys2/ucrt64/bin/libstdc++-6.dll release/
cp D:/Software/msys2/ucrt64/bin/libgcc_s_seh-1.dll release/
cp D:/Software/msys2/ucrt64/bin/libwinpthread-1.dll release/

# copy microtex resources
cp -r thirdparty/microtex/res release/

# copy app icon
cp thoughtforge.ico release/
```

### run

```bash
cd release
./thoughtforge.exe
```

---

## latex rendering

thoughtforge uses **microtex** (https://github.com/nanomichael/microtex), a self-contained c++ latex rendering library, to render math as base64-encoded png images embedded directly in the markdown preview.

**supported syntax:**
- inline: `$x^2 + y^2 = z^2$`
- block: `$$\int_0^\infty e^{-x^2} dx = \frac{\sqrt{\pi}}{2}$$`

no webengine, no javascript, no internet required.

---

## project structure

```
thought-forge/
├── cmakeLists.txt          # build configuration
├── thoughtforge.ico        # app icon
├── r.rc                   # windows resource script (icon embedding)
├── package.ps1             # build & package script
├── docs/
│   └── developer_guide.md  # architecture & modification guide
├── include/               # public headers
│   ├── mainwindow.h
│   ├── vaultengine.h
│   ├── sidebarexplorer.h
│   ├── workspacearea.h
│   └── wikilinkcompleter.h
├── src/                   # implementation
│   ├── main.cpp
│   ├── mainwindow.cpp
│   ├── vaultengine.cpp
│   ├── sidebarexplorer.cpp
│   ├── workspacearea.cpp
│   └── wikilinkcompleter.cpp
└── thirdparty/
    └── microtex/          # latex rendering library
```

---

## keyboard shortcuts

| shortcut | action |
|----------|--------|
| `ctrl+n` | new file |
| `ctrl+o` | open file |
| `ctrl+s` | save |
| `ctrl+shift+s` | save as |
| `ctrl+shift+o` | open folder |
| `ctrl+z` | undo |
| `ctrl+shift+z` | redo |
| `ctrl+x` | cut |
| `ctrl+c` | copy |
| `ctrl+v` | paste |
| `ctrl+a` | select all |
| `alt+left` | back |
| `alt+right` | forward |

---

## license

mit
