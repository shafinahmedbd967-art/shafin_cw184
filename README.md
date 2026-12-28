<h1 align="center">🧮 Shafin CW184</h1>

<p align="center">
  <b>A scientific calculator written in C</b>, with six apps inspired by the fx-991CW.<br/>
  The same C code runs as a <b>terminal program</b> and, compiled to <b>WebAssembly</b>, behind a calculator in the browser.
</p>

<p align="center">
  <a href="https://shafinahmedbd967-art.github.io/shafin_cw184/"><b>▶ Try it in your browser</b></a>
  &nbsp;·&nbsp; <a href="#-data-structures-and-algorithms">Data structures &amp; algorithms</a>
  &nbsp;·&nbsp; <a href="#-build-and-run">Build and run</a>
</p>

<p align="center">
  <img alt="C99" src="https://img.shields.io/badge/C-C99-00599C?logo=c&logoColor=white">
  <img alt="WebAssembly" src="https://img.shields.io/badge/WebAssembly-Emscripten-654FF0?logo=webassembly&logoColor=white">
  <img alt="Tests" src="https://img.shields.io/badge/tests-156_passing-2ea043">
  <img alt="Platforms" src="https://img.shields.io/badge/runs_on-Windows_·_Linux_·_macOS_·_browser-1E3640">
  <img alt="First semester project" src="https://img.shields.io/badge/first--semester-C_project-F2C230">
</p>

<p align="center">
  <img src="screenshots/web.png" alt="The web calculator: a petrol-blue calculator showing 2/3 + 1/4 = 11/12, next to a history tape" width="860">
</p>

---

## 📌 At a glance

| | |
|---|---|
| **What it is** | A scientific calculator, built as my first-semester C project. Every answer is computed by my own C engine: no `eval`, no maths library from the internet. |
| **Apps** | Calculate · Complex · Base-N · Matrix · Equation · Statistics |
| **Two front ends, one engine** | `cw184` in the terminal (Code::Blocks, VS Code, any C compiler) and a web calculator that runs the same C code as WebAssembly |
| **Size** | about 4,100 lines of C, plus 156 automatic tests |
| **What it shows** | stacks, queues, linked lists, structs, recursion, and classic algorithms: shunting-yard, Gaussian elimination, Newton's method, numerical integration, merge sort, least squares |

---

## 🖼️ The six apps

<p align="center"><img src="screenshots/apps.png" alt="Six LCD screens: Calculate shows 2/3+1/4 = 11/12; Complex shows (1+2i)(3−i) = 5+5i; Base-N shows AB+1 = AC with DEC, HEX, BIN and OCT; Matrix shows the inverse of a 2×2 matrix; Equation shows the roots 3 and 2 with the minimum; Statistics shows a linear regression" width="900"></p>

| App | What you can do |
|---|---|
| **Calculate** | `+ − × ÷`, powers and roots, exact **fractions** (`1/2 + 1/3 = 5/6`), trig in Deg / Rad / Gra, hyperbolic functions, `log`, `logₐb`, `ln`, `x!`, `nPr`, `nCr`, `Abs`, `GCD`, `LCM`, random numbers, `Pol` / `Rec`, 16 scientific constants, variables A–F, x, y, z and `Ans` |
| | **Calculus:** `∫(x², 0, 3) = 9`, `d/dx(x³, 2) = 12`, `Σ(x, 1, 100) = 5050` |
| | **CALC** (enter values for the variables), **SOLVE** (`x² + x = 6` → `x = 2`) |
| | **FORMAT** the answer: decimal, fraction, mixed fraction, engineering, **prime factors** (`360 = 2³×3²×5`), degrees-minutes-seconds |
| **Complex** | `i`, `a+bi` and polar `r∠θ` input and output, `Conj`, `Arg`, `ReP`, `ImP`, `√(−4) = 2i` |
| **Base-N** | binary, octal, decimal, hexadecimal (32-bit, two's complement), `and`, `or`, `xor`, `xnor`, `Not`, `Neg`; the answer is shown in all four bases at once |
| **Matrix** | up to 4×4: `+ − ×`, scalar ×, powers, determinant, inverse (`MatA⁻¹`), transpose, identity |
| **Equation** | simultaneous linear equations with 2, 3 or 4 unknowns; polynomials of degree 2, 3 and 4 (complex roots too), plus the minimum / maximum points |
| **Statistics** | 1-variable (mean, σ, s, min, Q₁, median, Q₃, max) and 2-variable with 7 regression types: linear, quadratic, logarithmic, e-exponential, ab-exponential, power, inverse; estimates ŷ and x̂ |

---

## 🧠 How it works

```mermaid
flowchart LR
    subgraph FE ["Front ends"]
      W["Web page<br/>index.html · style.css · app.js"]
      T["Terminal<br/>cli/main.c"]
    end
    W -->|"text: 'sin(30)+√2'"| A["api.c<br/>WebAssembly bridge,<br/>answers as JSON"]
    A --> P
    T --> P
    subgraph Engine ["C engine (engine/)"]
      L["lexer.c<br/>text → tokens"] --> P["parser.c<br/>shunting-yard → postfix<br/>→ value stack"]
      P --> V["value.c<br/>fractions · complex · format"]
      P --> N["numeric.c<br/>∫ d/dx Σ SOLVE"]
      P --> MX["matrix.c"]
      P --> B["basen.c"]
      EQ["equation.c"]
      ST["stats.c"]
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
| **Structs** | `cw.h` | one `Value` type holds an exact fraction, a complex number or a matrix |
| **2-D arrays** | `matrix.c`, `equation.c` | matrices and augmented matrices `[A │ b]` |
| **Recursion** | `matrix.c`, `numeric.c`, `stats.c` | determinant by cofactor expansion, adaptive integration, merge sort |
| **Shunting-yard** (Dijkstra) | `parser.c` | infix → postfix, with operator priority and right-associative `^` |
| **Euclid's algorithm** | `numeric.c` | GCD, LCM, and keeping fractions in lowest terms |
| **Continued fractions** | `value.c` | turning `0.375` back into `3/8` |
| **Trial division (6k ± 1)** | `numeric.c` | prime factorization |
| **Gaussian elimination** with partial pivoting | `equation.c` | simultaneous equations, also detects "No Solution" / "Infinite Solution" |
| **Gauss–Jordan elimination** | `matrix.c` | matrix inverse |
| **Durand–Kerner method** | `equation.c` | all roots of cubic and quartic equations, complex ones included |
| **Newton's method + bisection** | `numeric.c` | SOLVE |
| **Tanh-sinh and Gauss–Kronrod quadrature** | `numeric.c` | `∫`, even with a singular end point like `∫(1/√x, 0, 1) = 2` |
| **Five-point central difference** | `numeric.c` | `d/dx` |
| **Merge sort** | `stats.c` | sorting data for the median and quartiles |
| **Least squares** | `stats.c` | the seven regression types (log / exp / power fits are linearised first) |
| **Repeated division, two's complement** | `basen.c` | converting between bases, negative numbers in 32 bits |

---

## 💻 Build and run

### Terminal version

**Code::Blocks:** open `cw184.cbp` and press **F9** (Build and run).

**VS Code:** open the folder and press **Ctrl + Shift + B** (the build task is in `.vscode/tasks.json`), then run `./cw184` (`cw184.exe` on Windows).

**Any terminal with gcc:**

```bash
make            # builds ./cw184
make test       # runs the 156 engine tests
./cw184
```

Without `make`:

```bash
gcc -std=c99 -O2 cli/main.c engine/value.c engine/lexer.c engine/parser.c engine/numeric.c \
    engine/equation.c engine/stats.c engine/matrix.c engine/basen.c engine/history.c -o cw184 -lm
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

Plain keyboard spellings work everywhere: `*` `/` `sqrt(` `pi` `^2` `integrate(` `deriv(` `sum(`. Type `:help` for all commands.

### Web version

The web calculator is in [`web/`](web/). `web/engine.js` already contains the compiled C engine, so you can simply **open `web/index.html`** in a browser.

To rebuild the engine after changing the C code, install [Emscripten](https://emscripten.org) and run:

```bash
make web        # compiles engine/*.c → web/engine.js (WebAssembly inside)
```

---

## 🎮 Using the web calculator

| Key | What it does |
|---|---|
| **HOME** | choose an app |
| **SHIFT** | the next key does its yellow function (`STO`, `sin⁻¹`, `π`, `∫` …) |
| **EXE** / **SHIFT EXE** | calculate / show the answer as a decimal (≈) |
| **FORMAT** | show the last answer as a fraction, decimal, engineering, prime factors or degrees-minutes-seconds |
| **VARIABLE** / **SHIFT VARIABLE** | insert a variable / store Ans in one (`STO`) |
| **FUNCTION** | ∫, d/dx, Σ, logₐb, hyperbolic, probability and numeric functions (in Base-N: change the base, logic operators) |
| **CATALOG** | 16 scientific constants: c, h, G, g, electron mass, Avogadro … |
| **TOOLS** | **CALC**, **SOLVE**, history; in Statistics: results, regression type, frequency column, estimates |
| **▲** | scroll back through earlier calculations |
| **OK** | in Equation, Statistics and Matrix tables: solve / show results |

You can also type on your keyboard: numbers, `+ - * / ^ ( ) ,`, **Enter** = EXE, **Backspace** = DEL, **Esc** = AC, `s c t` = sin cos tan, `l n r` = log ln √, `p` = π. Click any line of the history tape to use it again.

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
│   ├── stats.c          statistics, regression, merge sort
│   ├── matrix.c         matrix arithmetic, determinant, inverse
│   ├── basen.c          number bases
│   ├── history.c        history as a doubly linked list
│   └── api.c            WebAssembly bridge (web version only)
├── cli/main.c           terminal version
├── tests/test_engine.c  156 tests with known answers
├── web/                 the web calculator (index.html, style.css, app.js, engine.js, fonts/)
├── cw184.cbp            Code::Blocks project
├── Makefile             make · make test · make web
├── .vscode/tasks.json   VS Code build task
└── .github/workflows/   publishes web/ to GitHub Pages after running the tests
```

---

## ⚖️ Compared with the real fx-991CW

This project covers the six apps above. It does not have the Spreadsheet, Table, Distribution, Vector, Ratio, Inequality and Math Box apps, unit conversions, or the textbook-style input (input is one line, like the calculator's "Line" input mode; answers are shown with stacked fractions). It has 16 scientific constants instead of 47.

---

## 👤 Author

**Shafin Ahmed**, CSE, Daffodil International University · [GitHub](https://github.com/shafinahmedbd967-art)

<sub>Inspired by the CASIO fx-991CW ClassWiz. This is an independent student project and is not affiliated with or endorsed by CASIO. Fonts: Archivo and Martian Mono (SIL Open Font License), a symbol subset of DejaVu Sans Mono; see <code>web/fonts/README.md</code>. The first version of this project (a single HTML page) is kept in <code>legacy/</code>.</sub>
