# thoughtforge developer guide

thoughtforge is a **local-first, dual-pane markdown editor** written in **c++17** and **qt 6**, designed to be **obsidian-compatible** with a lightweight zettelkasten-style linking engine and vault indexing.

---

## table of contents

- [1. architecture overview](#1-architecture-overview)
  - [1.1 vaultengine](#11-vaultengine)
  - [1.2 sidebarexplorer](#12-sidebarexplorer)
  - [1.3 workspacearea](#13-workspacearea)
  - [1.4 mainwindow](#14-mainwindow)
- [2. latex rendering pipeline](#2-latex-rendering-pipeline)
- [3. typography](#3-typography)
- [4. core mechanics](#4-core-mechanics)
- [5. how-to guides](#5-how-to-guides)

---

## 1. architecture overview

the app is split into **four cohesive components**, each with a clearly defined responsibility.

### 1.1 `vaultengine`

**files:** `include/vaultengine.h`, `src/vaultengine.cpp`

- pure **logic layer** with **no ui dependencies**.
- maintains an in-memory index of all files in the vault.
- performs **obsidian-style link translation** from `[[note]]` syntax into standard markdown with `file:///` urls.
- renders **latex math** to base64 png images using the microtex library.

key responsibilities:

- `buildvaultindex(const qstring &vaultroot)`  
  recursively walks the vault directory using `qdiriterator` and fills an internal `qhash<qstring, qstring>`:
  - maps **full filenames** (e.g. `image.png`) to their absolute paths.
  - for `.md` files, also maps the **base name** (e.g. `my note`) to the `.md` file path.

- `processobsidianlinks(const qstring &rawtext) const`  
  translates obsidian links into plain markdown links in two passes:
  - image links: `![[image]]`
  - note links: `[[note]]` and `[[note|alias]]`

- `processlatexmath(const qstring &text) const`  
  extracts latex math from text and renders it to base64 png using microtex:
  - block math: `$$...$$` → centered png image
  - inline math: `$...$` → inline png image

- `renderlatextobase64png(const qstring &latex, bool displaymode) const`  
  the core latex rendering function:
  1. passes the latex string to `tex::latex::parse()`
  2. creates a transparent `qimage` of the appropriate size
  3. uses `tex::graphics2d_qt` to paint the render onto the image
  4. encodes the result as a base64 png
  5. returns the base64 string for embedding in html `<img>` tags

### 1.2 `sidebarexplorer`

**files:** `include/sidebarexplorer.h`, `src/sidebarexplorer.cpp`

- inherits from `qwidget`.
- provides the **left-hand sidebar**:
  - a `qcombobox` to pick sort mode.
  - a `qtreeview` backed by a `qfilesystemmodel`.
- filters to show only `.md` files and directories.

key behavior:

- emits `fileselected(const qstring &filepath)` when a `.md` file is clicked.
- handles sorting logic based on the combo index.

### 1.3 `workspacearea`

**files:** `include/workspacearea.h`, `src/workspacearea.cpp`

- inherits from `qsplitter`.
- provides the **dual-pane workspace**:
  - left: editor (`qtextedit`) with a title label.
  - right: viewer (`qtextbrowser`) with a title label.

key responsibilities:

- exposes `editor()` and `viewer()` to the rest of the app.
- `setprocessedmarkdown(const qstring &markdown)` calls `m_viewer->setmarkdown(markdown)` to render processed markdown with embedded latex images.

### 1.4 `mainwindow`

**files:** `include/mainwindow.h`, `src/mainwindow.cpp`

- inherits from `qmainwindow`.
- owns:
  - `vaultengine` (logic).
  - `sidebarexplorer` (sidebar ui).
  - `workspacearea` (editor/viewer ui).
  - `qsettings` for persistent state.
- sets up the **menu bar**, keyboard shortcuts, and global window behavior.
- sets the **window icon** to `thoughtforge.ico` at startup.

key responsibilities:

- persists and restores the last opened vault folder via `qsettings`.
- wires signals between components.
- handles **file i/o** and the **unsaved changes guard**.

---

## 2. latex rendering pipeline

thoughtforge renders latex math using **microtex**, a lightweight, self-contained c++ latex rendering library. the pipeline is:

```
plain text → regex extraction → microtex parse → qimage → base64 png → html <img>
```

### 2.1 how it works

**where:** `vaultengine::processlatexmath` in `src/vaultengine.cpp`.

the function processes latex in two passes:

**block math pass (`$$...$$`)**:
```cpp
qregularexpression blockregex(r"(\$\$(.+?)\$\$)");
```
- matches multiline `$$...$$` blocks
- calls `renderlatextobase64png(math, true)` (display mode)
- wraps result in `<div style="text-align:center;margin:12px 0;"><img src="data:image/png;base64,..."/></div>`

**inline math pass (`$...$`)**:
```cpp
qregularexpression inlineregex(r"(\$(.+?)\$)");
```
- matches single-line `$...$` expressions
- calls `renderlatextobase64png(math, false)` (inline mode)
- wraps result in `<img src="data:image/png;base64,..." style="vertical-align:middle;"/>`

### 2.2 renderlatextobase64png

**where:** `vaultengine::renderlatextobase64png` in `src/vaultengine.cpp`.

```cpp
qbytearray vaultengine::renderlatextobase64png(const qstring &latex, bool displaymode) const
{
    // 1. convert qstring to std::wstring for microtex
    std::wstring wtex = latex.tostdwstring();

    // 2. parse with microtex
    tex::texrender *render = tex::latex::parse(
        wtex,
        displaymode ? 600 : 300,      // dpi
        displaymode ? 24.0f : 16.0f,  // font size
        displaymode ? 8.0f : 4.0f,    // preamble lines
        0xffe0e0e0);                   // background color

    if (!render) return qbytearray();

    // 3. create qimage with padding
    int w = render->getwidth() + 20;
    int h = render->getheight() + 20;
    qimage image(w, h, qimage::format::format_argb32);
    image.fill(qt::globalcolor::transparent);

    // 4. paint onto image
    qpainter painter(&image);
    painter.setrenderhint(qpainter::renderhint::antialiasing);
    painter.setrenderhint(qpainter::renderhint::textantialiasing);
    tex::graphics2d_qt g2(&painter);
    render->draw(g2, 10, 10);  // offset for padding
    delete render;

    // 5. encode as base64 png
    qbytearray ba;
    qbuffer buffer(&ba);
    buffer.open(qiodevice::openmodeflag::writeonly);
    qimagewriter writer(&buffer, "png");
    writer.write(image);

    return ba.tobase64();
}
```

### 2.3 microtex initialization

microtex is initialized once in the `vaultengine` constructor:

```cpp
vaultengine::vaultengine()
{
    qdir resdir(qcoreapplication::applicationdirpath() + qstringliteral("/res"));
    tex::latex::init(resdir.absolutepath().tostdwstring());
}
```

the `res/` folder (copied from `thirdparty/microtex/res/` to the build output) contains:
- font definition files (`.def.cpp`)
- symbol mappings
- font binary data (`.ttf`)

### 2.4 why microtex?

- **no webengine**: does not require qt webenginewidgets, which is not available in all qt builds (e.g., msys2 ucrt64).
- **no javascript**: pure c++ rendering, no embedded browser.
- **self-contained**: fonts and symbols are compiled in, no external dependencies at runtime.
- **portable**: static library, works on windows without additional runtime requirements.

---

## 3. typography

### 3.1 viewer (`qtextbrowser`)

the viewer renders markdown natively via qt's `setmarkdown()`. styling is applied via:

```cpp
m_viewer->setstyleheet(
    qstringliteral("qtextbrowser { padding: 10px; background: #1e1e1e; color: #dcddde; }"));
m_viewer->setopenexternallinks(true);
```

### 3.2 editor (`qtextedit`)

the editor runs in **plain text mode**. visual formatting is applied via `qtextblockformat`:

```cpp
qtextblockformat fmt;
fmt.setlineheight(140, qtextblockformat::proportionalheight);  // ~1.4x line height
fmt.setbottommargin(12);  // gap between paragraphs
```

---

## 4. core mechanics

### 4.1 vault index

maintained by `vaultengine::buildvaultindex`. uses `qhash<qstring, qstring>` for o(1) lookups of file paths by name.

### 4.2 obsidian link translation

converts `[[note]]` and `![[image]]` to standard markdown links with `file:///` urls, using `qregularexpression` and `qurl::fromlocalfile`.

### 4.3 performance guards

- `qsignalblocker` mutes signals during bulk operations.
- `qtextcursor::begineditblock()` / `endeditblock()` batches layout updates.

### 4.4 unsaved changes guard

`mainwindow::maybesave()` prompts before discarding modified documents.

---

## 5. how-to guides

### 5.1 change editor line-height

**where:** `workspacearea::seteditortext` in `src/workspacearea.cpp`.

find:
```cpp
fmt.setlineheight(140, qtextblockformat::proportionalheight);
```

adjust the first argument (e.g., `150` for looser text).

### 5.2 change editor paragraph spacing

**where:** same method.

find:
```cpp
fmt.setbottommargin(12);
```

adjust the pixel value for more or less gap between paragraphs.

### 5.3 change default vault location

**where:** `mainwindow::loadinitialvault` in `src/mainwindow.cpp`.

current behavior: reads `lastopenedfolder` from `qsettings`. fallback is `qdir::homepath()`.

to change the fallback:
```cpp
lastfolder = qstandardpaths::writablelocation(qstandardpaths::documentslocation)
             + "/thoughtforge";
```

### 5.4 add a new sorting method

**where:** `sidebarexplorer` in `src/sidebarexplorer.cpp`.

1. add a new item to the sort combo.
2. add a new `case` in `handlesortmodechanged(int index)`.

### 5.5 add a new obsidian link type

**where:** `vaultengine::processobsidianlinks` in `src/vaultengine.cpp`.

add a new `qregularexpression` and pass to process matches, looking up results in `m_vaultindex`.

---

happy hacking. most visual tweaks live in `workspacearea.cpp`; most logic tweaks live in `vaultengine.cpp` and `mainwindow.cpp`.
