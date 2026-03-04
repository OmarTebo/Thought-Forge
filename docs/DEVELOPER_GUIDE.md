# ThoughtForge Developer Guide

ThoughtForge is a **local-first, dual-pane Markdown editor** written in **C++17** and **Qt 6**, designed to be **Obsidian-compatible** with a lightweight Zettelkasten-style linking engine and vault indexing.

---

## Table of Contents

- [1. Architecture Overview](#1-architecture-overview)
  - [1.1 VaultEngine](#11-vaultengine)
  - [1.2 SidebarExplorer](#12-sidebarexplorer)
  - [1.3 WorkspaceArea](#13-workspacearea)
  - [1.4 MainWindow](#14-mainwindow)
- [2. Typography & CSS](#2-typography--css)
  - [2.1 Viewer (`QTextBrowser`)](#21-viewer-qtextbrowser)
  - [2.2 Editor (`QTextEdit`)](#22-editor-qtextedit)
- [3. Core Mechanics (Logic)](#3-core-mechanics-logic)
  - [3.1 Vault Index](#31-vault-index)
  - [3.2 Zettelkasten Translation](#32-zettelkasten-translation)
  - [3.3 Performance Guards](#33-performance-guards)
  - [3.4 Unsaved Changes Guard](#34-unsaved-changes-guard)
- [4. How-To Modification Guides](#4-how-to-modification-guides)
  - [4.1 Change Editor Line-Height (Soft Wraps)](#41-change-editor-line-height-soft-wraps)
  - [4.2 Change Editor Paragraph Spacing (Enter Key)](#42-change-editor-paragraph-spacing-enter-key)
  - [4.3 Change Default Vault Location](#43-change-default-vault-location)
  - [4.4 Add a New Sorting Method](#44-add-a-new-sorting-method)

---

## 1. Architecture Overview

The app is intentionally split into **four cohesive components**, each with a clearly defined responsibility. This keeps the codebase maintainable and makes it easy to evolve visuals and logic independently.

### 1.1 `VaultEngine`

**Files:** `include/VaultEngine.h`, `src/VaultEngine.cpp`

- Pure **logic layer** with **no UI dependencies**.
- Maintains an in-memory index of all files in the vault.
- Performs **Obsidian-style link translation** from `[[Note]]` syntax into standard Markdown with `file:///` URLs.

Key responsibilities:

- `buildVaultIndex(const QString &vaultRoot)`  
  Recursively walks the vault directory (using `QDirIterator`) and fills an internal `QHash<QString, QString>`:
  - Maps **full filenames** (e.g. `image.png`) to their absolute paths.
  - For `.md` files, also maps the **base name** (e.g. `My Note`) to the `.md` file path.

- `processObsidianLinks(const QString &rawText) const`  
  Translates Obsidian links into plain Markdown links in two passes:
  - Image links: `![[Image]]`
  - Note links: `[[Note]]` and `[[Note|Alias]]`

### 1.2 `SidebarExplorer`

**Files:** `include/SidebarExplorer.h`, `src/SidebarExplorer.cpp`

- Inherits from `QWidget`.
- Provides the **left-hand sidebar**:
  - A `QComboBox` to pick sort mode.
  - A `QTreeView` backed by a `QFileSystemModel`.
- Filters to show only `.md` files and directories.
- Hides the header and columns **1, 2, 3** to simulate a clean, single-column list view.

Key behavior:

- Emits `fileSelected(const QString &filePath)` when a `.md` file is clicked.
- Internally handles sorting logic based on the combo index, toggling between:
  - Name A–Z / Z–A (column 0, ascending/descending).
  - Modified date newest/oldest (column 3, descending/ascending).

### 1.3 `WorkspaceArea`

**Files:** `include/WorkspaceArea.h`, `src/WorkspaceArea.cpp`

- Inherits from `QSplitter`.
- Provides the **dual-pane workspace**:
  - Left: Editor (`QTextEdit`) with a title label.
  - Right: Viewer (`QTextBrowser`) with a title label.
- Each pane is wrapped in its own `QWidget` + `QVBoxLayout` so titles and content can be styled independently.

Key responsibilities:

- Exposes `editor()` and `viewer()` to the rest of the app.
- Handles:
  - Editor font, color, padding.
  - Viewer CSS, typography, and scroll-lock during markdown updates.
- Signals:
  - `editorTextChanged()` – emitted on editor `textChanged`.
  - `linkClicked(const QUrl &link)` – re-emits viewer `anchorClicked`.

### 1.4 `MainWindow`

**Files:** `include/MainWindow.h`, `src/MainWindow.cpp`

- Inherits from `QMainWindow`.
- Owns:
  - `VaultEngine` (logic).
  - `SidebarExplorer` (sidebar UI).
  - `WorkspaceArea` (editor/viewer UI).
  - `QSettings` for persistent state.
- Sets up the **menu bar** (File / Edit / View), keyboard shortcuts, and global window behavior.

Key responsibilities:

- Persists and restores the last opened vault folder via `QSettings`.
- Wires signals between components:
  - Sidebar file selection → file loading.
  - Editor text changes → live preview.
  - Viewer link clicks → internal navigation or external open.
- Handles **file I/O** (load/save/save-as) and the **unsaved changes guard**.

---

## 2. Typography & CSS

ThoughtForge aims to feel similar to Obsidian: generous line spacing, legible font metrics, and comfortable paragraph gaps. Typography is handled differently for the **Viewer** and the **Editor** because of how Qt treats rich text vs plain text.

### 2.1 Viewer (`QTextBrowser`)

**Where:** `src/WorkspaceArea.cpp` – inside the `WorkspaceArea` constructor.

The viewer renders Markdown as **HTML**, so it supports CSS via `QTextDocument::setDefaultStyleSheet`. In the constructor, after `m_viewer` is created:

- Base font is set to a modern UI font:
  - `QFont baseFont("Segoe UI", 11);`
  - `m_viewer->setFont(baseFont);`
- Obsidian-style CSS is injected via:
  - `m_viewer->document()->setDefaultStyleSheet(...)`
- Key CSS rules (simplified description):
  - `body`: uses `"Segoe UI", sans-serif`, `11pt`, and a subtle light-on-dark color.
  - `p, li`: `line-height: 1.6` and symmetric vertical margins.
  - `h1`, `h2`, `h3`: larger font sizes, stronger weights, and increased top margins.
  - `a`: colored links (`#58a6ff`) with no underline by default.
- Additional padding around content is set via:
  - `m_viewer->setStyleSheet("QTextBrowser { padding: 10px; border: none; }");`

#### Post-parsing paragraph spacing (`setProcessedMarkdown`)

**Where:** `WorkspaceArea::setProcessedMarkdown` in `src/WorkspaceArea.cpp`.

Qt’s internal Markdown → HTML conversion tends to flatten paragraph spacing, so after calling `setMarkdown(markdown)`, we walk the resulting `QTextDocument` block-by-block:

- For each `QTextBlock`:
  - If `fmt.headingLevel() == 0` (i.e., not a heading), we:
    - Set `fmt.setBottomMargin(12);` for paragraph spacing.
    - Set `fmt.setLineHeight(150, QTextBlockFormat::ProportionalHeight);` for comfortable line-height.
    - Apply these via a `QTextCursor` scoped to that block.
- The viewer’s vertical scroll position is captured/restored via `QScrollBar` so the preview doesn’t jump when formatting is applied.

### 2.2 Editor (`QTextEdit`)

**Where:** `WorkspaceArea` constructor and `WorkspaceArea::setEditorText` in `src/WorkspaceArea.cpp`.

The editor runs in **plain text mode**, not HTML. This means:

- CSS rules like `p { ... }` do **not** apply, because the text is not wrapped in `<p>` tags.
- Instead, we use a combination of:
  - `QFont` for font family/size.
  - `QTextBlockFormat` for line-height and paragraph spacing.

#### Editor visual setup

In the constructor:

- `m_editor` is created and styled:
  - `m_editor->setFont(baseFont);`
  - `m_editor->setStyleSheet("QTextEdit { padding: 10px; border: none; color: #dcddde; }");`
- The editor sits beneath two labels:
  - A static label (e.g. `"Editor"`).
  - A dynamic title label showing the current file name (`"Untitled"` initially).

#### Block formatting trick (`setEditorText`)

Because CSS is not available for plain text, we use **block formatting**:

- **Where:** `WorkspaceArea::setEditorText(const QString &text)`
- Behavior:
  1. `QSignalBlocker blocker(m_editor);` temporarily mutes `textChanged` signals so the live preview doesn’t fire repeatedly while loading or reformatting.
  2. `m_editor->setPlainText(text);` sets the raw text.
  3. A `QTextCursor` is created and an **edit block** is begun with `beginEditBlock()`, batching layout updates.
  4. A `QTextBlockFormat` is configured:
     - `setLineHeight(140, QTextBlockFormat::ProportionalHeight);` – ~1.4× line-height for comfortable soft wraps.
     - `setBottomMargin(12);` – gap between paragraphs (applied when the user presses Enter).
  5. The code iterates through each `QTextBlock` in the `QTextDocument` and applies the block format via `blockCursor.setBlockFormat(fmt);`.
  6. `endEditBlock()` is called to flush all changes in one operation.

This yields:

- **Soft wraps**: nicely spaced due to the line-height setting.
- **Paragraph breaks**: extra spacing after each paragraph due to `bottomMargin`.
- **Performance**: no UI freeze because:
  - Signals are blocked during the operation.
  - Formatting is applied inside an edit block, minimizing relayouts.

---

## 3. Core Mechanics (Logic)

### 3.1 Vault Index

**Where:** `VaultEngine::buildVaultIndex` in `src/VaultEngine.cpp`.

Purpose:

- Maintain a **fast, in-memory mapping** from names used in Obsidian-style links to absolute file paths.

Behavior:

- Uses `QDirIterator` in recursive mode starting from `vaultRoot`.
- For each file:
  - Inserts `info.fileName()` into the map with `info.absoluteFilePath()`.
  - If `suffix() == "md"` (case-insensitive), also inserts `info.completeBaseName()` with the same path.

This supports:

- Links like `![[image.png]]` and `![[image]]` (if the base name is unique).
- Note links like `[[My Note]]` resolving to `My Note.md`.

### 3.2 Zettelkasten Translation

**Where:** `VaultEngine::processObsidianLinks` in `src/VaultEngine.cpp`.

This function converts Obsidian-style links into **standard Markdown**, using two regex passes.

1. **Image pass**
   - Regex: `!\\[\\[(.*?)\\]\\]`
   - For each match:
     - Looks up the captured string in `m_vaultIndex`.
     - If found, builds:
       - `QUrl url = QUrl::fromLocalFile(targetPath);`
       - `QString urlString = url.toString().replace(" ", "%20");`
       - `![inner](urlString)`

2. **Note pass**
   - Regex: `(?<!!)\\[\\[(.*?)\\]\\]` (negative lookbehind to skip image links).
   - For each match:
     - Splits the inner text on `'|'`:
       - `targetName` (left of `|`) is the file to open.
       - `alias` (right of `|`) is the link label; defaults to `targetName` if omitted.
     - Looks up `targetName` in `m_vaultIndex`.
     - If found, builds:
       - `QUrl url = QUrl::fromLocalFile(targetPath);`
       - `QString urlString = url.toString().replace(" ", "%20");`
       - `[alias](urlString)`

This ensures:

- URLs are always valid (`%20` instead of spaces).
- Image and note links are both supported in a way that works with standard Markdown renderers that understand `file:///` URLs.

### 3.3 Performance Guards

**Where:** `WorkspaceArea::setEditorText` in `src/WorkspaceArea.cpp`.

Problem addressed:

- Naively formatting the document after every text change can trigger **hundreds of `textChanged` signals**, which in turn repeatedly trigger the live preview and regex processing, causing freezes on large files.

Solution:

- Use `QSignalBlocker` to **silence signals** while bulk operations are performed:
  - `const QSignalBlocker blocker(m_editor);`
- Use `QTextCursor::beginEditBlock()` / `endEditBlock()` to:
  - Batch changes so Qt’s layout engine only performs a minimal number of recalculations.
- Iterate blocks explicitly and apply `QTextBlockFormat` in one pass.

Net effect:

- Editor formatting is applied efficiently.
- Live preview only runs **once** per programmatic update.

### 3.4 Unsaved Changes Guard

**Where:** `MainWindow::maybeSave()` and `MainWindow::closeEvent` in `src/MainWindow.cpp`.

Goal:

- Prevent accidental data loss by prompting the user whenever a modified document might be discarded.

Key points:

- Checks `m_workspace->editor()->document()->isModified()`.
- If not modified, returns `true` immediately.
- Otherwise, shows a `QMessageBox::warning` with options:
  - **Save** – calls `saveFile()`; if save is successful and the document is no longer modified, returns `true`.
  - **Discard** – returns `true` without saving.
  - **Cancel** – returns `false` to abort the operation.
- Used in:
  - `closeEvent` (window close).
  - `newFile()`, `openFile()`, `openFolder()`.
  - Navigation via sidebar or internal markdown links when jumping to another file.

---

## 4. How-To Modification Guides

This section is a quick-reference for common tweaks.

### 4.1 Change Editor Line-Height (Soft Wraps)

**Where:** `WorkspaceArea::setEditorText` in `src/WorkspaceArea.cpp`.

Look for:

- `fmt.setLineHeight(140, QTextBlockFormat::ProportionalHeight);`

To adjust:

- Increase the first argument (e.g. `150`, `160`) for more vertical space between soft-wrapped lines.
- Decrease for a tighter look.

Example:

- For slightly looser text:
  - `fmt.setLineHeight(150, QTextBlockFormat::ProportionalHeight);`

### 4.2 Change Editor Paragraph Spacing (Enter Key)

**Where:** Same method: `WorkspaceArea::setEditorText`.

Look for:

- `fmt.setBottomMargin(12);`

This value (in pixels) controls the **gap between paragraphs** when the user presses Enter.

Examples:

- Larger gap: `fmt.setBottomMargin(16);`
- Tighter paragraphs: `fmt.setBottomMargin(8);`

Remember: this does not affect soft-wrap spacing, only the space after a block (paragraph).

### 4.3 Change Default Vault Location

**Where:** `MainWindow::loadInitialVault()` in `src/MainWindow.cpp`.

Current behavior:

- Reads `LastOpenedFolder` from `QSettings` using:
  - Organization: `"ThoughtForgeApp"`
  - Application: `"ThoughtForge"`
- If the setting is missing or points to a non-existent directory, defaults to `QDir::homePath()`.

To change the **fallback default**:

- Replace `QDir::homePath()` with a hard-coded path or environment-dependent path of your choice.

Example:

- Use a `ThoughtForge` subfolder in the user’s documents directory:

```cpp
QString lastFolder = m_settings->value("LastOpenedFolder").toString();
if (lastFolder.isEmpty() || !QDir(lastFolder).exists()) {
    lastFolder = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)
                 + "/ThoughtForge";
}
```

To change where the **persisted value** is written:

- Edit `MainWindow::setVaultRoot` (same file) where `m_settings->setValue("LastOpenedFolder", m_currentVaultRoot);` is called.

### 4.4 Add a New Sorting Method

**Where:** `SidebarExplorer` in `include/SidebarExplorer.h` and `src/SidebarExplorer.cpp`.

Steps:

1. **Add a new option to the sort combo**  
   In the `SidebarExplorer` constructor, find:

   ```cpp
   m_sortCombo->addItem("Name (A-Z)");
   m_sortCombo->addItem("Name (Z-A)");
   m_sortCombo->addItem("Mod Date (Newest)");
   m_sortCombo->addItem("Mod Date (Oldest)");
   ```

   Append your new sort mode, e.g.:

   ```cpp
   m_sortCombo->addItem("Name (Case-Insensitive)");
   ```

2. **Handle the new index in `handleSortModeChanged`**  
   In `SidebarExplorer::handleSortModeChanged(int index)`, there is a `switch` that maps indices to `(column, order)` pairs.

   Add a new `case` with the new index (remember indices are zero-based and must match the order in which you added items):

   ```cpp
   case 4:
       // Example: reuse column 0 but adjust order or add custom logic
       column = 0;
       order = Qt::AscendingOrder;
       break;
   ```

3. **(Optional) Implement custom sort behavior**  
   For more advanced behavior (e.g., sort by note title extracted from YAML frontmatter), you can:
   - Subclass `QFileSystemModel` and override `lessThan` in a custom `QSortFilterProxyModel`.
   - Plug that proxy between the model and the `QTreeView`.

   This requires wiring the proxy into `SidebarExplorer` instead of the raw `QFileSystemModel`.

---

Happy hacking. ThoughtForge’s architecture is intentionally straightforward: **`VaultEngine` for meaning, `SidebarExplorer` for navigation, `WorkspaceArea` for presentation, and `MainWindow` for orchestration**. Most visual tweaks live in `WorkspaceArea.cpp`; most logic tweaks live in `VaultEngine.cpp` and `MainWindow.cpp`. Adjust confidently. 💡

