# VS Code Quick Start

This project is already configured for VS Code. You only need to open the
folder and press a few shortcuts.

## 1. Open the project

1. Extract the ZIP file.
2. Open **Visual Studio Code**.
3. **File → Open Folder**.
4. Select the `SmartBankTokenSystem` folder that contains `README.md`.
5. If VS Code asks to install recommended extensions, click **Install**
   (the C/C++ extension is already installed on this computer).

## 2. Build

Press:

```
Ctrl + Shift + B
```

You should see:

```
Using compiler: ...\mingw64\bin\gcc.exe
[OK] Build successful: SmartBankTokenSystem.exe
```

If the build task does not run, open the Command Palette with
`Ctrl + Shift + P`, choose **Tasks: Run Build Task**, and select
**Build SmartBank (GCC)**.

## 3. Run the console app

Open the Command Palette:

```
Ctrl + Shift + P  →  Tasks: Run Task  →  Run SmartBank (Console)
```

The app starts in the VS Code terminal. Click inside the terminal, press Enter,
and use the menu numbers.

> The task uses `run.bat`, which rebuilds first and then starts the app.

## 4. Debug (optional)

Press **F5**. This builds the project, starts GDB and opens a separate console
window for the app.

The debugger path is set in `.vscode/launch.json`. It points to the MinGW GDB
installed by WinGet. If you move MinGW, update that path.

## 5. Open the website

`Ctrl + Shift + P` → **Tasks: Run Task** → **Open Website Demo**.

Or double-click `website/index.html`.

## 6. Open the branch TV display

`Ctrl + Shift + P` → **Tasks: Run Task** → **Open TV Board.**

It opens `website/tv.html` — a full-screen monitor page with the three counters,
the waiting queue, branch notices and a chime plus spoken announcement whenever
a token is called.

* Click **Enable sound** (or **Test chime**) once; browsers need one click
  before they allow audio.
* Use **Full screen** for the TV.
* Press **F11** in the browser if you prefer the browser's own full screen.

### Desk + TV together

For a realistic two-screen setup, run **Tasks: Run Task** →
**Serve Website (localhost)** (or `serve_website.bat`). It starts a local server
and opens:

* <http://localhost:8080/index.html> — desk dashboard
* <http://localhost:8080/tv.html> — TV display

Call a token on the dashboard and the TV chimes, announces it and flashes the
counter within about a second.

## Useful files

| File | Purpose |
| --- | --- |
| `.vscode/tasks.json` | Build, run, website, TV and server tasks |
| `.vscode/launch.json` | F5 debug configuration (GDB) |
| `.vscode/c_cpp_properties.json` | IntelliSense include paths |
| `.vscode/settings.json` | Adds GCC to the terminal PATH |
| `build.bat` | Finds GCC and compiles all C files |
| `run.bat` | Builds and starts the app |
| `start_tv.bat` | Opens the TV display |
| `serve_website.bat` | Local server for desk + TV sync |

## Keyboard summary

| Action | Shortcut |
| --- | --- |
| Build | `Ctrl + Shift + B` |
| Run task menu | `Ctrl + Shift + P` → Tasks: Run Task |
| Debug | `F5` |
| Integrated terminal | `` Ctrl + ` `` |
| Command palette | `Ctrl + Shift + P` |

## If something fails

**`gcc` not found** — install MinGW with:

```bat
winget install BrechtSanders.WinLibs.POSIX.UCRT
```

Then restart VS Code. `build.bat` searches the WinGet install automatically.

**F5 cannot find GDB** — use the **Run SmartBank (Console)** task instead, or
update `miDebuggerPath` in `.vscode/launch.json`.

**Terminal closes immediately** — the app is interactive. Run it through the
task or from a terminal; do not double-click the EXE if you want to read the
menu.
