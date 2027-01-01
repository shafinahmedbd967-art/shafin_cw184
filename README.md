<h1 align="center">🧮 Shafin CW184</h1>

<p align="center">
  <b>A scientific calculator written in C</b>, with all 13 apps of the fx-991CW, and more room in each.<br/>
  The same C code runs as a <b>terminal program</b>, in the <b>browser</b> (WebAssembly) and as an <b>Android app</b>.
</p>

<p align="center">
  <a href="https://shafinahmedbd967-art.github.io/shafin_cw184/"><img alt="Open the calculator" src="https://img.shields.io/badge/▶_Open_the_calculator-F2C230?style=for-the-badge&labelColor=1E3640"></a>
  &nbsp;
  <a href="https://github.com/shafinahmedbd967-art/shafin_cw184/releases/latest"><img alt="Download the Android app" src="https://img.shields.io/badge/Download_the_Android_app-3DDC84?style=for-the-badge&logo=android&logoColor=white&labelColor=1E3640"></a>
</p>

<p align="center">
  <img alt="C99" src="https://img.shields.io/badge/C-C99-00599C?logo=c&logoColor=white">
  <img alt="WebAssembly" src="https://img.shields.io/badge/WebAssembly-Emscripten-654FF0?logo=webassembly&logoColor=white">
  <img alt="Tests" src="https://img.shields.io/badge/tests-253_passing-2ea043">
  <img alt="Apps" src="https://img.shields.io/badge/apps-13-F2C230">
  <img alt="Works offline" src="https://img.shields.io/badge/PWA-works_offline-5A0FC8?logo=pwa&logoColor=white">
  <img alt="Platforms" src="https://img.shields.io/badge/runs_on-Android_·_Windows_·_Linux_·_macOS_·_browser-1E3640">
</p>

<!-- VIDEO: on GitHub, edit this file, delete the <p> block below and drag media/Shafin-CW184-launch.mp4 into its place. GitHub then shows a video player here. -->
<p align="center">
  <a href="media/Shafin-CW184-launch.mp4"><img src="screenshots/video-poster.jpg" alt="Watch the 55-second tour of Shafin CW184" width="860"></a>
</p>

---

## 📌 At a glance

| | |
|---|---|
| **What it is** | A scientific calculator that started as my first-semester C project. Every answer is computed by my own C engine: no `eval`, no maths library from the internet. |
| **Apps** | Calculate · Statistics · Distribution · Spreadsheet · Table · Equation · Inequality · Complex · Base-N · Matrix · Vector · Ratio · Math Box |
| **Bigger than the real one** | 10×10 matrices (real: 4×4) · spreadsheet A–J × 100 rows (real: A–E × 45) · statistics with 10 variables (real: 2) · 10 unknowns (real: 4) · polynomials and inequalities up to degree 6 (real: 4) · tables of 200 rows (real: 45) · vectors of 10 numbers (real: 3) |
| **Three ways to use it** | `cw184` in the terminal · the web calculator · an installable phone app that works offline |
| **Size** | about 5,800 lines of C, plus 253 automatic tests |
| **What it shows** | stacks, queues, linked lists, structs, recursion, graph search (DFS with cycle detection) and classic algorithms: shunting-yard, Gaussian elimination, Newton's method, numerical integration, merge sort, least squares |

---

## 📱 On your phone

<p align="center"><img src="screenshots/phone.png" alt="Three phone screens: the HOME screen with the app tiles, the spreadsheet with a Sum formula, and a 10 by 10 matrix" width="820"></p>

There are two ways to put it on an Android phone. Both work without internet after the first time.

| | How |
|---|---|
| **Android app (APK)** | Open the [latest release](https://github.com/shafinahmedbd967-art/shafin_cw184/releases/latest) on your phone, download `Shafin-CW184.apk` and open it. If Android asks, allow *Install unknown apps* for your browser. A newer APK installs over the old one. |
| **Install from the browser** | Open the [web calculator](https://shafinahmedbd967-art.github.io/shafin_cw184/) in Chrome, then **⋮ → Install app** (on iPhone: Share → *Add to Home Screen*). |

On a phone the calculator fills the whole screen, the LCD grows with the screen, keys vibrate lightly (can be turned off in Settings), you can swipe on the LCD to scroll big tables, and the phone's back button works like **BACK**. Your matrices, vectors, spreadsheet and settings are kept when you close the app.

The APK is built by GitHub Actions ([`android.yml`](.github/workflows/android.yml)) with [Capacitor](https://capacitorjs.com): the `web/` folder, C engine included, is packed into a native Android app.

---

## 🖼️ The 13 apps

| App | What you can do |
|---|---|
| **Calculate** | `+ − × ÷`, powers and roots, exact **fractions** (`1/2 + 1/3 = 5/6`), trig in Deg / Rad / Gra, hyperbolic functions, `log`, `logₐb`, `ln`, `x!`, `nPr`, `nCr`, `Abs`, `GCD`, `LCM`, random numbers, `Pol` / `Rec`, variables A–F, x, y, z and `Ans` |
| | **Calculus:** `∫(x², 0, 3) = 9`, `d/dx(x³, 2) = 12`, `Σ(x, 1, 100) = 5050` · **CALC** and **SOLVE** (`x² + x = 6` → `x = 2`) |
| | **47 scientific constants** (CODATA 2018), **unit conversions** in 12 groups (`5in▶cm`, `100km/h▶m/s`, `212°F▶°C`, and Bangladeshi units: `1bigha▶katha`, `tola`, `mon`), **engineering symbols** (k, M, µ, n …) |
| | **FORMAT** the answer: decimal, fraction, mixed fraction, engineering, **prime factors** (`360 = 2³×3²×5`), degrees-minutes-seconds |
| **Statistics** | 1-variable (mean, σ, s, min, Q₁, median, Q₃, max) and 2-variable with 7 regression types; estimates ŷ and x̂; frequency column |
| | **Multi-Variable: 3 to 10 variables** (x₁ … x₉, y) with up to 100 rows: mean, Σ, σ, s, min and max of each, the **correlation matrix**, **multiple linear regression** y = a + b₁x₁ + b₂x₂ + … with R², and estimates of ŷ |
| **Distribution** | Normal PD / CD, Inverse Normal (left, right, centre), Binomial PD / CD, Poisson PD / CD, for one x or a list of up to 45 |
| **Spreadsheet** | columns **A–J**, **100 rows**; numbers and formulas like `=A1×2+Sum(B1:B5)`; `Sum` `Mean` `Min` `Max`; relative and `$`absolute references; Fill Formula, Fill Value, Copy / Cut & Paste, Auto Calc on/off, *Circular ERROR* for formulas that refer to themselves |
| **Table** | f(x) and g(x) from a start to an end value in steps, up to **200 rows** |
| **Equation** | simultaneous linear equations with **2 to 10 unknowns**; polynomials of **degree 2 to 6** (complex roots too) with minimum / maximum points |
| **Inequality** | `ax² + bx + c > 0` and up to **degree 6**, with `>` `<` `≥` `≤`; answers like `x < 2, 3 < x`, *All Real Numbers* or *No Solution* |
| **Complex** | `i`, `a+bi` and polar `r∠θ` input and output, `Conj`, `Arg`, `ReP`, `ImP`, `√(−4) = 2i` |
| **Base-N** | binary, octal, decimal, hexadecimal (32-bit, two's complement), `and`, `or`, `xor`, `xnor`, `Not`, `Neg` |
| **Matrix** | MatA–MatD up to **10×10**: `+ − ×`, powers, determinant, inverse, transpose, identity, `Abs`, and beyond the real one: `Ref`, `Rref`, `Rank`, `Trace` |
| **Vector** | VctA–VctD with **2 to 10 numbers**: dot product `•`, cross product `×`, `Angle`, `UnitV`, length `Abs` |
| **Ratio** | `A : B = X : D` and `A : B = C : X` |
| **Math Box** | dice roll and coin toss with 1–6 dice or coins and up to 1000 attempts, as a list or as relative frequencies |

**Settings:** angle unit, Norm 1 / Norm 2 / Fix / Sci, engineering symbols, fraction and complex result, decimal mark (dot or comma), digit separator, key vibration.

---

## 🧠 How it works

```mermaid
flowchart LR
    subgraph FE ["Front ends"]
      W["Web page and phone app<br/>index.html · style.css · app.js"]
      T["Terminal<br/>cli/main.c"]
    end
    W -->|"text: 'sin(30)+√2'"| A["api.c<br/>WebAssembly bridge,<br/>answers as JSON"]
    A --> P
    T --> P
    subgraph Engine ["C engine (engine/)"]
      L["lexer.c<br/>text → tokens"] --> P["parser.c<br/>shunting-yard → postfix<br/>→ value stack"]
      P --> V["value.c<br/>fractions · complex · format"]
      P --> N["numeric.c<br/>∫ d/dx Σ SOLVE"]
      P --> MX["matrix.c<br/>up to 10×10"]
      P --> VC["vector.c"]
      P --> B["basen.c"]
      SS["spreadsheet.c<br/>DFS over cells"] --> P
      EQ["equation.c"]
      ST["stats.c"]
      D["distrib.c"]
      X["extra.c<br/>inequality · ratio<br/>table · units"]
      H["history.c<br/>linked list"]
    end
```

The web page only draws the keys and the screen. When you press **EXE**, `app.js` sends the expression as text to the C engine and shows the answer it gets back.

### One calculation, step by step: `2 + 3 × 4`

| Step | File | What happens |
|---|---|---|
| 1 | `lexer.c` | The text becomes tokens: `2` `+` `3` `×` `4` |
| 2 | `parser.c` | The **shunting-yard algorithm** reorders them into postfix with an operator **stack**: `2 3 4 × +` |
| 3 | `parser.c` | The postfix queue is evaluated with a value **stack**: push 2, push 3, push 4, `×` pops 3 and 4 and pushes 12, `+` pops 2 and 12 and pushes 14 |
| 4 | `value.c` | The answer is formatted: `14` (or a fraction like `5/6`, or `1.219326311×10¹⁷`) |
| 5 | `history.c` | The calculation is added to the front of the history **linked list** |

Operator priority follows the real calculator, so `1÷2π` means `1÷(2π)` and `−2² = −4`.

---

## 📚 Data structures and algorithms

| Concept | Where | Used for |
|---|---|---|
| **Stack** | `parser.c` | the operator stack in shunting-yard, and the value stack that evaluates postfix |
| **Queue** | `parser.c` | the postfix (RPN) output, read front to back |
| **Doubly linked list** | `history.c` | calculation history: newest at the head, the oldest is freed after 30 entries |
| **Structs** | `cw.h` | one `Value` type holds an exact fraction, a complex number, a matrix or a vector |
| **2-D arrays** | `matrix.c`, `equation.c` | matrices and augmented matrices `[A │ b]` |
| **Recursion** | `matrix.c`, `numeric.c`, `stats.c`, `spreadsheet.c` | determinant by cofactor expansion, adaptive integration, merge sort, working out the cells a formula needs |
| **Depth-first search with cycle detection** | `spreadsheet.c` | a formula's cells are worked out first; a cell met again while it is still "being worked out" means a circle → *Circular ERROR* |
| **Shunting-yard** (Dijkstra) | `parser.c` | infix → postfix, with operator priority and right-associative `^` |
| **Euclid's algorithm** | `numeric.c` | GCD, LCM, and keeping fractions in lowest terms |
| **Continued fractions** | `value.c` | turning `0.375` back into `3/8` |
| **Trial division (6k ± 1)** | `numeric.c` | prime factorization |
| **Gaussian elimination** with partial pivoting | `equation.c` | simultaneous equations, also detects "No Solution" / "Infinite Solution" |
| **Gauss–Jordan elimination** | `matrix.c` | matrix inverse, `Ref` and `Rref`, rank |
| **LU-style elimination** | `matrix.c` | determinants of 5×5 to 10×10 matrices (cofactor expansion needs n! steps: 3,628,800 for 10×10; elimination needs about n³ = 1000) |
| **Durand–Kerner method** | `equation.c` | all roots of polynomials of degree 3 to 6, complex ones included; also used by the Inequality app |
| **Sign test between roots** | `extra.c` | inequalities: the real roots split the number line, one test point per piece |
| **Error function, bisection, log-gamma** | `distrib.c` | normal CD, inverse normal, and binomial / Poisson probabilities for large N without overflow |
| **Newton's method + bisection** | `numeric.c` | SOLVE |
| **Tanh-sinh and Gauss–Kronrod quadrature** | `numeric.c` | `∫`, even with a singular end point like `∫(1/√x, 0, 1) = 2` |
| **Five-point central difference** | `numeric.c` | `d/dx` |
| **Merge sort** | `stats.c` | sorting data for the median and quartiles |
| **Least squares** | `stats.c` | the seven regression types (log / exp / power fits are linearised first) |
| **Normal equations** (XᵀX)β = Xᵀy | `stats.c` | multiple regression with up to 9 x variables, solved by the same Gaussian elimination as the Equation app |
| **Repeated division, two's complement** | `basen.c` | converting between bases, negative numbers in 32 bits |

---

## 💻 Build and run

### Terminal version

**Code::Blocks:** open `cw184.cbp` and press **F9** (Build and run).

**VS Code:** open the folder and press **Ctrl + Shift + B** (the build task is in `.vscode/tasks.json`), then run `./cw184` (`cw184.exe` on Windows).

**Any terminal with gcc:**

```bash
make            # builds ./cw184
make test       # runs the 253 engine tests
./cw184
```

Without `make`:

```bash
gcc -std=c99 -O2 cli/main.c engine/value.c engine/lexer.c engine/parser.c engine/numeric.c \
    engine/equation.c engine/stats.c engine/matrix.c engine/basen.c engine/history.c \
    engine/vector.c engine/distrib.c engine/extra.c engine/spreadsheet.c -o cw184 -lm
```

A session looks like this:

```text
menu> 1
== Calculate ==   (:help for help, :back for the menu)
calc> 1/2+1/3
  = 5/6
calc> :dec
  = 0.8333333333
calc> 2sin(30)+√16
  = 5
calc> integrate(x^2,0,3)
  = 9
calc> 360
  = 360
calc> :prime
  = 2³×3²×5
calc> :solve x²+x=6
  start value? 1
  x = 2
  L-R = 0
```

Plain keyboard spellings work everywhere: `*` `/` `sqrt(` `pi` `^2` `integrate(` `deriv(` `sum(` `5in->cm`. Type `:help` for all commands, `:const` for the constants and `:units` for the unit conversions.

The menu has all 13 apps. The spreadsheet in the terminal:

```text
menu> 12
== Spreadsheet ==   columns A-J, rows 1-100
sheet> A1=12
sheet> B1=4
sheet> C1==A1×B1
sheet> :fill A2:A5 =A1+1
sheet> J1==Sum(A1:A5)
```

### Web version

The web calculator is in [`web/`](web/). `web/engine.js` already contains the compiled C engine, so you can simply **open `web/index.html`** in a browser.

To rebuild the engine after changing the C code, install [Emscripten](https://emscripten.org) and run:

```bash
make web        # compiles engine/*.c → web/engine.js (WebAssembly inside)
```

`web/sw.js` (the service worker) keeps a copy of the files so the calculator opens offline. When you change a file in `web/`, raise `VERSION` at the top of `sw.js` so phones download the new copy.

### Android app

GitHub Actions builds it on every push ([`android.yml`](.github/workflows/android.yml)) and puts `Shafin-CW184.apk` on the Releases page. To build it yourself you need Node.js 22, JDK 21 and the Android SDK (Android Studio installs both):

```bash
npm install
npx cap sync android              # copies web/ into the Android project
cd android && ./gradlew assembleDebug
# → android/app/build/outputs/apk/debug/app-debug.apk
```

Or open the `android/` folder in Android Studio and press ▶. The APK is signed with a fixed debug key (`android/app/cw184-debug.keystore`, password `android`, like Android's own debug key) so new versions install over old ones. For the Play Store, sign with a private key instead.

---

## 🎮 Using the web calculator

| Key | What it does |
|---|---|
| **HOME** | choose an app |
| **SHIFT** | the next key does its yellow function (`STO`, `sin⁻¹`, `π`, `∫` …) |
| **EXE** / **SHIFT EXE** | calculate / show the answer as a decimal (≈) |
| **FORMAT** | show the last answer as a fraction, decimal, engineering, prime factors or degrees-minutes-seconds |
| **VARIABLE** / **SHIFT VARIABLE** | insert a variable / store Ans in one (`STO`) |
| **FUNCTION** | ∫, d/dx, Σ, logₐb, hyperbolic, probability and numeric functions, plus each app's own (Matrix: det, Ref, Rref…; Vector: •, Angle, UnitV; Spreadsheet: Sum, Mean, Min, Max, cell letters; Base-N: bases and logic) |
| **CATALOG** | 47 scientific constants in 6 groups, unit conversions, engineering symbols, all functions |
| **TOOLS** | **CALC**, **SOLVE**, history; each app's extras (Statistics: regression, estimates; Spreadsheet: Fill, Copy & Paste, Auto Calc; Math Box: again, frequency view) |
| **▲** | scroll back through earlier calculations |
| **OK** | in tables: solve / show results; on a matrix answer: open it in a scrollable grid; in the Spreadsheet: edit the cell |
| **Tap** | menu items, app tiles and cells can be tapped; while editing a spreadsheet formula, tapping another cell types its name |

You can also type on your keyboard: numbers, `+ - * / ^ ( ) ,`, **Enter** = EXE, **Backspace** = DEL, **Esc** = AC, `s c t` = sin cos tan, `l n r` = log ln √, `p` = π, and in the Spreadsheet `A`–`J`, `:` and `$`. Click any line of the history tape to use it again.

---

## 📁 Project structure

```
shafin_cw184/
├── engine/              the calculator engine in C99
│   ├── cw.h             shared types and the engine's functions
│   ├── internal.h       tokens, shared by the lexer and the parser
│   ├── lexer.c          text → tokens
│   ├── parser.c         shunting-yard, evaluation, variables
│   ├── value.c          fractions, complex numbers, result formatting
│   ├── numeric.c        ∫, d/dx, Σ, SOLVE, GCD, primes, n!
│   ├── equation.c       linear systems and polynomials
│   ├── stats.c          statistics (1, 2 and up to 10 variables), regression, merge sort
│   ├── matrix.c         matrices up to 10×10: determinant, inverse, Ref, Rref, rank
│   ├── vector.c         dot and cross product, angle, unit vector
│   ├── distrib.c        normal, binomial and Poisson distributions
│   ├── spreadsheet.c    cells A1–J100, formulas, fill, copy, cycle detection
│   ├── extra.c          inequalities, ratios, number tables, unit conversions
│   ├── basen.c          number bases
│   ├── history.c        history as a doubly linked list
│   └── api.c            WebAssembly bridge (web version only)
├── cli/main.c           terminal version
├── tests/test_engine.c  253 tests with known answers
├── web/                 the web calculator (index.html, style.css, app.js, engine.js, fonts/)
│   ├── manifest.webmanifest   makes it installable as an app
│   ├── sw.js            service worker: works offline
│   └── icons/           app icons
├── android/             the Android app project (Capacitor), built into an APK
├── capacitor.config.json · package.json   settings for the Android build
├── media/               the 55-second launch video
├── cw184.cbp            Code::Blocks project
├── Makefile             make · make test · make web
├── .vscode/tasks.json   VS Code build task
└── .github/workflows/   pages.yml: tests, then GitHub Pages · android.yml: the APK
```

---

## ⚖️ Compared with the real fx-991CW

| | fx-991CW | Shafin CW184 |
|---|---|---|
| Apps | 13 | the same 13 |
| Matrix | up to 4×4 | up to **10×10**, plus Ref, Rref, Rank, Trace |
| Vector | 2 or 3 numbers | **2 to 10** |
| Spreadsheet | A–E, 45 rows | **A–J, 100 rows**, kept after closing |
| Statistics | 1 or 2 variables | up to **10 variables**, correlation matrix, multiple regression |
| Simultaneous equations | up to 4 unknowns | up to **10** |
| Polynomials, inequalities | degree 2–4 | degree **2–6** (inequalities from degree 1) |
| Table | 45 rows (30 with g(x)) | **200 rows** |
| Math Box | 1–3 dice or coins, 250 attempts | **1–6**, **1000** attempts |
| Scientific constants | 47 | 47 (CODATA 2018) |
| Unit conversions | about 40 | **73 units in 12 groups**, any unit to any unit in a group |
| Input | textbook (MathI) or line | line input, with stacked fractions in the answers |
| Not included | | the QR code feature and textbook-style input |

---

## 👤 Author

**Shafin Ahmed**, CSE, Daffodil International University · [GitHub](https://github.com/shafinahmedbd967-art)

<sub>Inspired by the CASIO fx-991CW ClassWiz. This is an independent student project and is not affiliated with or endorsed by CASIO. Fonts: Archivo and Martian Mono (SIL Open Font License), a symbol subset of DejaVu Sans Mono; see <code>web/fonts/README.md</code>. The first version of this project (a single HTML page) is kept in <code>legacy/</code>. The Android app uses Capacitor (MIT License).</sub>
