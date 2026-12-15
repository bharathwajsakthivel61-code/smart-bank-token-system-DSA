# Smart Bank Token System

A complete **C + Data Structures** mini project for a bank token / queue
management system, plus a realistic website: a desk dashboard and a branch
**TV display with chime and voice announcements**.

The C application is a menu-driven console program. It is ready to run in
**Visual Studio Code** (tasks and debugger included) and also includes a
**Visual Studio 2022** solution. The website is self-contained HTML/CSS/JS and
can be opened in any browser.

---

## 1. What is included

| Folder / file | Purpose |
| --- | --- |
| `.vscode/` | VS Code build/run/debug tasks and IntelliSense settings |
| `VSCODE_GUIDE.md` | Short VS Code quick-start guide |
| `build.bat` | Finds GCC and compiles the project |
| `run.bat` | Builds and runs the console app |
| `SmartBankTokenSystem.exe` | Prebuilt 64-bit EXE (convenience only) |
| `SmartBankTokenSystem.sln` | Visual Studio solution — double-click to open |
| `SmartBankTokenSystem.vcxproj` | C project file (Debug/Release, x64/Win32) |
| `include/common.h` | Shared structs, constants and function prototypes |
| `src/main.c` | Menus, token issue/call/complete flows, reports, undo |
| `src/datastructures.c` | Queue, priority heap, hash table, BST and stack |
| `src/ui.c` | Console UI helpers, colours, input validation |
| `data/customers.txt` | Sample customer records (loaded at startup) |
| `website/` | Desk dashboard, branch TV display, shared state and sound |
| `run_console.bat` | Build + run from a normal command prompt |
| `start_website.bat` | Opens the desk dashboard in the default browser |
| `start_tv.bat` | Opens the branch TV display (full-screen monitor page) |
| `serve_website.bat` | Local server so desk and TV share live data |
| `serve_website.ps1` | Dependency-free static server used by the `.bat` |
| `docs/PROJECT_REPORT.md` | Short report for college submission |

---

## 2. Run in VS Code (recommended)

The project includes `.vscode/tasks.json`, `launch.json` and
`c_cpp_properties.json`, so you do not have to type compiler commands.

1. **Extract the ZIP** to a normal folder.
2. Open **VS Code** → **File** → **Open Folder** →
   select the `SmartBankTokenSystem` folder (the folder containing this
   `README.md`).
3. If VS Code asks, install the recommended **C/C++** extension
   (`ms-vscode.cpptools`). It is already installed on this machine.
4. Press **Ctrl + Shift + B** to build.
   The terminal should end with:
   `[OK] Build successful: SmartBankTokenSystem.exe`
5. Open the Command Palette (**Ctrl + Shift + P**) → **Tasks: Run Task** →
   **Run SmartBank (Console)**.
   The app runs inside the VS Code terminal — click the terminal and use the
   menu numbers.
6. To debug, press **F5** (uses GDB and opens an external console).

### Open the website from VS Code

**Ctrl + Shift + P** → **Tasks: Run Task** → **Open Website Demo**, or
**Open TV Board**, or **Serve Website (localhost)**.

The GCC path is detected automatically by `build.bat` (it checks `PATH`, then
the WinGet WinLibs install on this machine, then common MinGW locations).
The debugger path in `.vscode/launch.json` points to the installed WinLibs
`gdb.exe`; update that one line if you move MinGW somewhere else.

---

## 3. Run in Visual Studio (alternative)

1. Extract the ZIP file.
2. Open `SmartBankTokenSystem.sln` with **Visual Studio 2022**.
3. Choose **Debug** and **x64** in the toolbar.
4. Press **Ctrl + F5** (Start Without Debugging).
5. The console window opens. Press **Enter** on the welcome screen.
6. Use the menu numbers `1` – `9`, and `0` to exit.

The project is already configured with:

* `include/` on the include path.
* Console subsystem.
* Working directory = solution folder, so `data/customers.txt` is found.
* `_CRT_SECURE_NO_WARNINGS` so the classic C string functions build cleanly.

> **Using Visual Studio 2019?** If it reports that toolset `v143` is missing,
> right-click the project → **Properties** → **General** → **Platform Toolset**
> → select **Visual Studio 2019 (v142)** → **OK**, then build again.

If Visual Studio says the C++ workload is missing, run the Visual Studio
Installer and add **Desktop development with C++**.

---

## 4. Run the website

### Option A — one click (single screen)

* Double-click `website/index.html`, **or**
* Run `start_website.bat`, **or**
* From VS Code: **Tasks: Run Task** → **Open Website Demo**.

### Option B — desk + TV on the same machine (recommended)

Run `serve_website.bat` (or **Tasks: Run Task** → **Serve Website (localhost)**).
It starts a local server and opens both pages:

| Page | Address | Use |
| --- | --- | --- |
| Desk dashboard | <http://localhost:8080/index.html> | Operator window |
| Branch TV display | <http://localhost:8080/tv.html> | Large screen / second monitor |

Both pages read the same saved queue, so calling a token on the desk makes the
TV chime and announce it within a second.

The site starts with sample tokens and stores changes in your browser's
`localStorage`. Use **Reset demo** to restore the sample branch.

### Website sections

| Section | What it does |
| --- | --- |
| **Dashboard** | Issue tokens, priority lane checkbox, three live counter cards, **Sound** toggle |
| **Queues** | Priority and regular lanes with live waiting timers |
| **Register** | Every token with lane, status, counter and time; filter by status |
| **Reports** | Total issued/completed, average wait/service, service bar chart, counter performance, priority share, recent completions, **Export CSV** and **Print** |
| **Search** | Find by token number (`T-004`), account (`SB1002`) or name |
| **Activity** | Latest branch events (issue, call, complete, undo) |
| **About** | How the site maps to the C data structures and how to run the C app |

### Branch TV display (`tv.html`)

A monitor-style screen designed to be shown full screen at the counter hall:

* **Now serving** — three large counter panels with token, customer and service.
  The panel flashes when a new token is called.
* **Next in queue** — next seven tokens in calling order, with live wait times,
  priority waiting count and average service time.
* **Announcement overlay** — token and counter appear over the whole screen.
* **Sound** — a three-note chime plus a spoken announcement:
  *“Token number 8. Please proceed to counter 3.”* Generated by the Web Audio
  API and the browser's speech synthesis; no audio files to download.
* **Live sync** — reads the desk queue every second and on browser storage
  events, so it needs no server code of its own.
* **Controls** — Sound on/off, Test chime, Full screen, and a link back to the
  desk.
* **Branch notices ticker** at the bottom.

> Browsers only allow audio after one click. On first open the TV page asks
> **Enable sound**; click it once (or use **Test chime**). The choice is
> remembered. If you continue without sound, the screen still updates silently.

Sound can also be switched from the desk dashboard with the **Sound: On/Off**
button; the same chime and voice play when a token is called from there.

> The website is a visual demonstration of the same logic. It is not connected
> to the C program; the C program is the actual DSA project.

---

## 5. Main features

* Issue regular or priority tokens.
* Priority lane for senior citizens, VIP and differently-abled customers.
* Three service counters.
* Call the next token and complete a service.
* Live queue board with waiting time and estimated wait.
* Search a token by number or a customer by account number.
* Reports: total issued, waiting, served, average wait/service, service
  breakdown and counter performance.
* Undo the last call or completion.
* Customer records are loaded/saved in `data/customers.txt`.
* Input validation for account numbers, names and menu choices.

The website mirrors these features and adds a token register, charts, CSV
export, printing, a branch TV display and spoken announcements.

### Menu

```
1  Issue New Token
2  Call Next Token
3  Complete Service
4  Search Token / Customer
5  Live Queue Board
6  Reports & Statistics
7  Undo Last Action
8  Save Customer Data
9  Help / DSA Notes
0  Exit
```

### Sample accounts

| Account | Customer | Priority |
| --- | --- | --- |
| `SB1001` | Anita Rao | No |
| `SB1002` | Rahul Mehta | Yes |
| `SB1003` | Priya Sharma | No |

Enter one of these account numbers when issuing a token and the name is filled
automatically — this demonstrates the hash-table lookup.

---

## 6. Data structures used

| Structure | Where it is used | Why |
| --- | --- | --- |
| **Circular queue** | Regular token lane | FIFO service, O(1) enqueue/dequeue |
| **Max heap** | Priority lane | Highest priority served first; O(log n) insert/remove |
| **Hash table** | Customer records by account | Average O(1) lookup, separate chaining |
| **Binary search tree** | Completed token archive | Sorted in-order reports, O(log n) average search |
| **Stack** | Undo history | O(1) push/pop of the last action |

Priority ordering inside the heap is: **priority flag first**, then the smaller
token number (earlier issue time). This keeps equal-priority customers in FIFO
order.

---

## 7. Build from the command line

This machine already has MinGW GCC installed through WinGet. The easiest option
is:

```bat
build.bat
run.bat
```

`build.bat` automatically finds GCC (including the WinGet WinLibs install), so
you can also do it manually:

```bat
gcc -std=c11 -g -Wall -Wextra -static -I include src\main.c src\datastructures.c src\ui.c -o SmartBankTokenSystem.exe
SmartBankTokenSystem.exe
```

`run_console.bat` does both steps and keeps the window open afterwards.

---

## 8. Project structure

```
SmartBankTokenSystem/
├── .vscode/
│   ├── tasks.json
│   ├── launch.json
│   ├── c_cpp_properties.json
│   ├── settings.json
│   └── extensions.json
├── SmartBankTokenSystem.sln
├── SmartBankTokenSystem.vcxproj
├── SmartBankTokenSystem.vcxproj.filters
├── SmartBankTokenSystem.exe
├── build.bat
├── run.bat
├── include/
│   └── common.h
├── src/
│   ├── main.c
│   ├── datastructures.c
│   └── ui.c
├── data/
│   └── customers.txt
├── website/
│   ├── index.html        desk dashboard
│   ├── tv.html           branch TV display
│   ├── css/
│   │   ├── style.css
│   │   └── tv.css
│   └── js/
│       ├── store.js      shared queue state
│       ├── sound.js      chime + speech
│       ├── app.js        dashboard logic
│       └── tv.js         TV display logic
├── docs/
│   └── PROJECT_REPORT.md
├── run_console.bat
├── start_website.bat
├── start_tv.bat
├── serve_website.bat
├── serve_website.ps1
└── README.md
```

---

## 9. Troubleshooting

**VS Code says `gcc` was not found.**
Install it with:

```bat
winget install BrechtSanders.WinLibs.POSIX.UCRT
```

Then restart VS Code. `build.bat` also searches the default WinGet install
folder automatically.

**F5 cannot find `gdb.exe`.**
Open `.vscode/launch.json` and update `miDebuggerPath` to the `gdb.exe` inside
your MinGW `bin` folder. The **Run SmartBank (Console)** task does not need GDB.

**The window closes immediately when I run the EXE directly.**
Open it from a terminal (`cmd`), use the **Run SmartBank (Console)** task, or run
it from Visual Studio with Ctrl+F5. The program waits for input.

**Customer data is not saved.**
The app writes to `data/customers.txt` relative to the current working
directory. In VS Code and Visual Studio this is the project/solution folder. If
you run the EXE from another folder, a `data` folder is created there instead.

**Coloured text shows strange characters.**
The app enables Virtual Terminal Processing on Windows 10/11. If you use an
older console, run it in Windows Terminal or remove the `uiInit()` call in
`main()`.

**The website does not remember data.**
Some browsers block `localStorage` for `file://` pages. Run the site through a
local server (`serve_website.bat`) or use the **Reset demo** button.

**The TV display does not update when I call a token.**
Open both pages through `serve_website.bat` so they share one address
(`localhost:8080`). On `file://`, the desk and TV usually share data in the same
browser profile, but a local server is the reliable option.

**There is no sound on the TV page.**
Browsers block audio until the page is clicked. Click **Enable sound** (or
**Test chime**) once. The choice is remembered. The TV must also not be muted
in the Windows volume mixer.

**The voice is in the wrong language or sounds robotic.**
The page uses the first `en-IN`, `en-GB` or `en` voice installed on the system.
Install an English voice in Windows Settings → Time & Language → Speech if the
list is empty. The chime still plays if speech is unavailable.

---

## 10. Notes for evaluation

* All core operations are implemented from scratch — no STL, no external
  libraries.
* The code is split into UI and data-structure modules.
* Every queue/heap/BST/stack operation is a separate function with comments.
* The website demonstrates the expected user experience and can be shown
  alongside the console application.
* The TV board demonstrates a real branch monitor: live counters, waiting
  queue, chime and spoken "token … proceed to counter …" announcements.

Enjoy the project!
