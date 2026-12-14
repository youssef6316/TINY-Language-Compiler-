# TINY Compiler Studio: Scanner & Recursive-Descent Parser
[![Language](https://img.shields.io/badge/Language-C%2B%2B17-00599C?logo=c%2B%2B)](https://en.cppreference.com/w/cpp/17)
[![Framework](https://img.shields.io/badge/GUI-Qt%206%20%2F%20Qt%205-41CD52?logo=qt)](https://www.qt.io/)
[![Platform](https://img.shields.io/badge/Platform-Windows%20(Standalone%20.exe)-0078D6?logo=windows)](https://github.com)
[![License](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

A professional desktop compiler front-end for the **TINY Programming Language**, engineered in **Modern C++ (C++17)** and **Qt Widgets**. It has two tabs:

- **Scanner (part 1):** a DFA lexical analyzer that turns TINY source code into a token stream.
- **Parser (part 2):** a **recursive-descent parser** that reads a `tokenvalue , tokentype` list, says whether the program is **accepted** by the TINY grammar, and **draws its syntax tree** (Louden Fig. 3.9 style).

It is Built in strict accordance with Kenneth C. Louden's compiler construction specifications and the course requirements, featuring an organized **Model-View-Controller (MVC)** architecture, a deterministic finite automaton (DFA) state machine, real-time error diagnostics, and automated standalone Windows executable packaging.

---

## Visual Design & User Interface

The application interface implements the **Developer Minimalism** design system specified in Google Stitch project **`TINY Lexical Analyzer Studio`**:

- **Dark Mode Ergonomics:** Built upon deep charcoal surfaces (`#131313`, `#1E1E22`, `#202020`) with semantic accent highlights (`#007ACC` primary blue, `#61DAC1` identifier mint, `#F6BB84` literal amber, `#FFB4AB` error red).
- **Split-Pane Layout (`QSplitter`):** Dynamically resizable 50/50 split dividing the source code editor from the analysis grid.
- **Trigger Center (`Scan Code`):** The `Scan Code` hero action button acts as the central execution trigger; loading a file populates the editor without auto-running, giving the user explicit control over when lexical analysis starts.
- **Alerting Red `Clear` Button:** Highlighted with a distinct red palette (`#381518`, `#78262C` border, `#FFA4A8` text) to clearly signal destructive state clearing.
- **Prominent `Export Tokens` Button:** Positioned at the top-right corner of the toolbar for immediate one-click file exports.
- **Monospaced Code Editor (`CodeEditor`):** Custom line-number gutter, active line tracking, and automatic line-jump highlighting for compiler errors.
- **Structured Token Grid (`QTableWidget`):** Color-coded category chips, lexeme strings, token types, and syntactic descriptions.
- **Interactive Search Filter:** Real-time filtering across lexemes, categories, and token types.
- **Diagnostics Ribbon:** Visual warning bar with error codes (`LEX_ERR_001`), line and column indicators, and one-click **"Go to line"** navigation.

---

## Architecture Overview (MVC Pattern)

The codebase is organized into dedicated subdirectories separating concerns:

```mermaid
flowchart LR
    subgraph View ["Views Layer (src/views/)"]
        MW["MainWindow (Scanner tab)"]
        CE["CodeEditor (Line Numbers)"]
        TW["QTableWidget (Token Stream)"]
        DR["Diagnostics Ribbon"]
        PP["ParserPage (Parser tab)"]
        TV["SyntaxTreeView (tree diagram)"]
    end

    subgraph Controller ["Controllers Layer (src/controllers/)"]
        MC["MainController"]
    end

    subgraph Model ["Models Layer (src/models/)"]
        SC["Scanner (DFA State Machine)"]
        TK["Token / TokenType"]
        RD["TokenListReader"]
        PR["Parser (Recursive Descent)"]
        ST["SyntaxTree (TreeNode)"]
    end

    subgraph Utils ["Utils Layer (src/utils/)"]
        TH["Theme & Badges"]
    end

    MW -->|Triggers Scan / File I/O| MC
    MC -->|Runs getToken / tokenizeAll| SC
    SC -->|Generates| TK
    MC -->|Delivers Tokens & Metrics| MW
    MW -->|Populates| TW
    MW -->|Renders Errors| DR
    CE -->|Syncs Line / Col| MW
    MW -->|Send to Parser| PP
    PP -->|Parse token list| MC
    MC -->|Reads lines| RD
    RD -->|Tokens| PR
    PR -->|Builds| ST
    PP -->|Draws| TV
    MW -.->|Styles UI| TH
```

### Component Breakdown
1. **Models Layer (`src/models/`):**
   - Pure C++17 without GUI dependencies; can be compiled and verified independently.
   - `Token.h` / `Token.cpp`: Strongly typed `TokenType` enum and `Token` structure storing lexeme string values, source positions, and export formatting.
   - `Scanner.h` / `Scanner.cpp`: Implements the `getToken()` lexical state machine, whitespace stripping, comment removal (`{ ... }` and `// ...`), and maximal munch lookahead.
   - `TokenListReader.h` / `.cpp`: Reads the parser's input (`tokenvalue , tokentype` per line) and reports bad lines.
   - `Parser.h` / `Parser.cpp`: Recursive-descent parser, one function per EBNF rule, stops at the first syntax error.
   - `SyntaxTree.h` / `.cpp`: Louden-style `TreeNode` (statements and expressions, sibling-linked sequences) and `printTree()`.
2. **Controllers Layer (`src/controllers/`):**
   - `MainController.h` / `MainController.cpp`: Coordinates file I/O with UTF-8 encoding, token export formatting, scan/parse benchmarking (`std::chrono`), and syntax tree export.
3. **Views Layer (`src/views/`):**
   - `MainWindow.h` / `MainWindow.cpp`: Desktop GUI, menus, toolbars, split-pane layout, and diagnostics alert ribbon.
   - `CodeEditor.h` / `CodeEditor.cpp`: Line-number gutter painting, cursor tracking, and error line jumping.
   - `ParserPage.h` / `ParserPage.cpp`: The Parser tab: token-list editor, verdict ribbon (accepted / not accepted), export actions.
   - `SyntaxTreeView.h` / `SyntaxTreeView.cpp`: Zoomable `QGraphicsView` that lays out and draws the syntax tree.
4. **Utils Layer (`src/utils/`):**
   - `Theme.h` / `Theme.cpp`: QSS application stylesheet and HTML badge generators for token categories.

---

## TINY Language Lexical Specification

### 1. Recognized Token Set
| Token Type | Value / Syntax Example | Category | Description |
| :--- | :--- | :--- | :--- |
| `SEMICOLON` | `;` | Delimiter | Statement Terminator |
| `IF` | `if` | Keyword | Conditional Branch Introducer |
| `THEN` | `then` | Keyword | Conditional Consequent Block |
| `ELSE` | `else` | Keyword | Conditional Alternative Block |
| `END` | `end` | Keyword | Block Terminus |
| `REPEAT` | `repeat` | Keyword | Iteration Loop Introducer |
| `UNTIL` | `until` | Keyword | Loop Termination Condition |
| `READ` | `read` | Keyword | Input Instruction |
| `WRITE` | `write` | Keyword | Output Instruction |
| `ASSIGN` | `:=` | Operator | Variable Assignment |
| `EQUAL` | `=` | Operator | Equality Comparison |
| `LESSTHAN` | `<` | Operator | Relational Less-Than Comparison |
| `PLUS` | `+` | Operator | Arithmetic Addition |
| `MINUS` | `-` | Operator | Arithmetic Subtraction |
| `MULT` | `*` | Operator | Arithmetic Multiplication |
| `DIV` | `/` | Operator | Arithmetic Division |
| `OPENBRACKET` | `(` | Delimiter | Left Grouping Parenthesis |
| `CLOSEDBRACKET` | `)` | Delimiter | Right Grouping Parenthesis |
| `IDENTIFIER` | `x`, `abc`, `fact`, `temp1` | Identifier | Sequence of letters and alphanumerics |
| `NUMBER` | `0`, `12`, `289` | Number | Sequence of decimal digits |
| `UNKNOWN` | `@`, `$`, `#`, lone `:`, etc. | Error | Unrecognized symbol or invalid sequence |

### 2. DFA State Machine
The lexical analyzer operates as a Deterministic Finite Automaton with the following states:
- `START`: Initial state scanning incoming characters.
- `INNUM`: Accumulates digits until a non-digit delimiter is encountered (lookahead character unread).
- `INID`: Accumulates alphanumeric characters until a non-alphanumeric character is encountered; checks reserved keywords table.
- `INASSIGN`: Encountered `:`; expects `=`. If `=`: returns `ASSIGN` (`:=`); otherwise reports `UNKNOWN` error.
- `INCOMMENT_CURLY`: Consumes characters inside curly braces `{ ... }` until `}` is reached.
- `INCOMMENT_LINE`: Consumes single-line comments (`// ...`) until newline or EOF.
- `DONE`: Final state returning the extracted `Token`.

---

## Input Modes & File I/O Specifications

The scanner takes two types of inputs:
1. **File Input via `QFileDialog`:** Click **"Open File"** or press `Ctrl+O` to load `.tny` or `.txt` source files.
2. **Direct Code Writing / Copy-Paste:** Directly type or paste TINY code into the left editor pane.

### Triggering Analysis
Click **"Scan Code"** (or press `F5`) to trigger lexical analysis on the loaded or edited source text.

### Exporting Tokens
Click **"Export Tokens"** (or press `Ctrl+S`) at the top-right toolbar to dump the generated token sequence into a text file in the required format:
```text
<tokenvalue> , <tokentype>
```

#### Example Output:
```text
read , READ
x , IDENTIFIER
; , SEMICOLON
if , IF
0 , NUMBER
< , LESSTHAN
x , IDENTIFIER
then , THEN
fact , IDENTIFIER
:= , ASSIGN
1 , NUMBER
; , SEMICOLON
```

---

## TINY Parser (Part 2)

### Input
One token per line, in the format **`tokenvalue , tokentype`** (spaces around the comma are optional):
```text
read,READ
x, IDENTIFIER
;,SEMICOLON
```
Token types use the exact course spelling: `SEMICOLON IF THEN ELSE END REPEAT UNTIL IDENTIFIER ASSIGN READ WRITE LESSTHAN EQUAL PLUS MINUS MULT DIV OPENBRACKET CLOSEDBRACKET NUMBER`.

There are three ways to get a token list into the Parser tab:
1. **Type or paste** it into the left editor.
2. **Open** a token-list file (`Open…` in the tab, `Ctrl+Shift+O`, or the toolbar's Open File while the Parser tab is active).
3. **Send to Parser** (`Ctrl+F6`) from the Scanner tab: it scans the code, copies the tokens over and parses them.

Press **Parse ▶** (`F6`) to run the parser.

### Output
- **Verdict:** a green **ACCEPTED** ribbon, or a red **NOT ACCEPTED** ribbon with the first error, e.g.
  `Syntax error: Expected THEN but found WRITE "write" [line 8]`, plus a *Go to line* button that highlights the token in the input.
- **Syntax tree:** drawn like Louden's Fig. 3.9. Statements are rectangles, expressions are ovals, the statements of a sequence are joined left-to-right, and children hang below their parent. Ctrl + wheel zooms, drag pans, and *Fit* shows the whole tree. Clicking a node highlights the token that created it.
- **Export:** *Export Tree…* writes the tree as indented text (`Read: x`, `If`, `  Op: <` …); *Save Image…* writes a PNG.

### Grammar (EBNF) implemented by the recursive-descent parser
```text
program       -> stmt-sequence
stmt-sequence -> statement { ; statement }
statement     -> if-stmt | repeat-stmt | assign-stmt | read-stmt | write-stmt
if-stmt       -> if exp then stmt-sequence [ else stmt-sequence ] end
repeat-stmt   -> repeat stmt-sequence until exp
assign-stmt   -> identifier := exp
read-stmt     -> read identifier
write-stmt    -> write exp
exp           -> simple-exp [ comparison-op simple-exp ]
comparison-op -> < | =
simple-exp    -> term { addop term }
addop         -> + | -
term          -> factor { mulop factor }
mulop         -> * | /
factor        -> ( exp ) | number | identifier
```
Each nonterminal is one C++ function in `Parser.cpp`. The current token alone decides which rule to apply (LL(1)). The `{ }` loops replace the left recursion of the BNF grammar and build left-associative operator nodes. Because `;` *separates* statements, there is no `;` before `end`, `until`, `else` or at the end of the program.

### Error handling
- Cancelling an Open/Save dialog does nothing. A missing or unreadable file shows an error box.
- An empty input shows an information box.
- Bad token-list lines (missing comma, unknown type, `UNKNOWN` lexical-error tokens) are reported with their line number.
- The first syntax error is reported as *expected X but found Y*, with a hint for common mistakes (missing `;`, extra `;`).

---

## Automated Standalone Windows Executable CI/CD

This repository includes a production-grade GitHub Actions workflow (`.github/workflows/build_windows.yml`) that automatically:
1. Triggers on any `git push` or `pull_request`.
2. Sets up the MSVC compiler toolchain, CMake, and Ninja on a clean `windows-latest` runner.
3. Installs Qt 6.6 via `jurplel/install-qt-action`.
4. Compiles the project and runs the automated unit test suite (`ctest`).
5. Invokes `windeployqt` to collect all required Qt shared libraries (`Qt6Core.dll`, `Qt6Gui.dll`, `Qt6Widgets.dll`, `qwindows.dll` platform plugin, styles, etc.).
6. Packages the standalone executable and assets into **`TINY-Lexical-Analyzer-Windows-x64.zip`**.
7. Publishes the zip archive as an artifact downloadable directly from GitHub without needing Qt or C++ development tools installed on your PC.

---

> 📘 **New to the codebase?** Read the [Developer Guide](Docs/DEVELOPER_GUIDE.md) — a phase-by-phase walkthrough of the build, startup, UI, scanner DFA, presentation, export, tests and CI, with diagrams.

## Local Build Instructions

### Prerequisites
- **Compiler:** GCC 9+ (MinGW-w64), Clang, or MSVC 2019/2022 (C++17 support required).
- **Build System:** CMake 3.25 or later (for presets) and Ninja.
- **Framework:** Qt 6.3 or later (Ubuntu: `sudo apt install qt6-base-dev ninja-build`).

### 1. Configure and Build (CLI with CMake Presets)
The build files live in the `cmake/` folder (`cmake/CMakeLists.txt` and `cmake/CMakePresets.json`).
Presets use the **Ninja** generator and put build output in `build/<preset>/` at the repository root.

```bash
# Clone the repository
git clone https://github.com/youssef-osama11/TINY-Language-Compiler.git
cd TINY-Language-Compiler/cmake

# Configure + build + run unit tests in one step
cmake --workflow --preset debug        # or: --preset release
```

Or step by step:
```bash
cd cmake
cmake --preset debug                   # configure  -> build/debug
cmake --build --preset debug           # build TINYScanner + ScannerUnitTests + ParserUnitTests
```

| Preset    | Build type | Output dir       |
|-----------|------------|------------------|
| `debug`   | Debug      | `build/debug/`   |
| `release` | Release    | `build/release/` |

### 2. Run the Application
```bash
cd cmake
cmake --build --preset run-debug       # builds (if needed) and launches TINYScanner
# or run the binary directly from the repo root:
./build/debug/TINYScanner
```

### 3. Run the Unit Tests
```bash
cd cmake
ctest --preset debug
# Or run the standalone unit test binaries:
../build/debug/ScannerUnitTests
../build/debug/ParserUnitTests
```

> **IDE note:** point your IDE at the `cmake/` folder as the CMake source directory
> (VS Code CMake Tools: `"cmake.sourceDirectory": "${workspaceFolder}/cmake"`).

---

## Testing Assets
The `/assets` directory contains sample TINY files for manual testing and verification:
1. **`assets/sample1_factorial.tny`:** Louden's classic factorial algorithm.
2. **`assets/sample2_invalid.tny`:** Demonstration of invalid characters (`@`, lone `:`, `$`, `#`).
3. **`assets/sample3_fibonacci.tny`:** Fibonacci series computation in TINY.
4. **`assets/parser_factorial_tokens.txt`:** The token list from the parser project description (accepted, gives the Fig. 3.9 tree).
5. **`assets/parser_ifelse_tokens.txt`:** if/else with brackets and precedence (accepted).
6. **`assets/parser_invalid_tokens.txt`:** An `if` without `then` (not accepted, error on line 8).

---

## Project Structure

```text
TINY-Language-Compiler/
├── .github/
│   └── workflows/
│       └── build_windows.yml         # Automated standalone .exe build & packaging
├── assets/
│   ├── sample1_factorial.tny         # Sample TINY program for testing
│   ├── sample2_invalid.tny           # Sample program with lexical errors
│   ├── sample3_fibonacci.tny         # Sample Fibonacci program
│   ├── parser_factorial_tokens.txt   # Parser input from the project description
│   ├── parser_ifelse_tokens.txt      # Parser input using if/else and brackets
│   └── parser_invalid_tokens.txt     # Parser input with a syntax error
├── Docs/
│   ├── ScannerProjectDescription.pdf # Course project specifications
│   ├── ProjectDocumentation.pdf      # project documentation
│   └── DEVELOPER_GUIDE.md            # phase-by-phase developer guide
├── src/
│   ├── main.cpp                      # Application entry point
│   ├── models/
│   │   ├── Token.h                   # Token structure & TokenType enum
│   │   ├── Token.cpp                 # Token serialization & export formatting
│   │   ├── Scanner.h                 # DFA Lexer state machine model
│   │   ├── Scanner.cpp               # getToken() & maximal munch scanner
│   │   ├── TokenListReader.h/.cpp    # "tokenvalue , tokentype" list reader
│   │   ├── Parser.h/.cpp             # Recursive-descent parser (one function per rule)
│   │   └── SyntaxTree.h/.cpp         # TreeNode & printTree()
│   ├── controllers/
│   │   ├── MainController.h          # MVC Controller header
│   │   └── MainController.cpp        # File I/O & scan execution orchestration
│   ├── views/
│   │   ├── MainWindow.h              # MVC Main View header
│   │   ├── MainWindow.cpp            # Split-pane UI layout, slots & diagnostics
│   │   ├── CodeEditor.h              # Custom editor header with line gutter
│   │   ├── CodeEditor.cpp            # Line numbers & error line jumping
│   │   ├── ParserPage.h/.cpp         # Parser tab (input, verdict, exports)
│   │   └── SyntaxTreeView.h/.cpp     # Syntax tree diagram (QGraphicsView)
│   └── utils/
│       ├── Theme.h                   # Theme styling & badge generator header
│       └── Theme.cpp                 # QSS dark theme & category color mapping
├── tests/
│   ├── test_scanner.cpp              # Scanner unit tests
│   └── test_parser.cpp               # Reader & parser unit tests
├── cmake/
│   ├── CMakeLists.txt                # Modern CMake configuration
│   └── CMakePresets.json             # Debug/Release configure, build, test & run presets
├── README.md                         # Comprehensive documentation
└── LICENSE                           # MIT License
```

---

## Academic & Engineering Credits
Developed for the **Compiler Design Course (Senior 2)**.
- **Specification:** Louden, Kenneth C. *Compiler Construction: Principles and Practice*.
- **Design System:** `TINY Lexical Analyzer Studio`.
- **Author:** Senior Engineering Team.
