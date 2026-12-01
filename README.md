![Ferris Step lesson 55: an example that keeps the Orange Dart's +8 attack while changing its appearance to a Sugarcane Sword, and the 83-lesson index](docs/screenshot.png)

English | [繁體中文](README.zh-TW.md)

# Ferris Step

Ferris Step is a Rust course for readers who have never programmed before. All 83 lessons (00–82) are available in Traditional Chinese, and lessons 00–20 and 55 are also available in English, with every lesson title in English. Part one begins by planning the opening of a side-scrolling adventure game, then covers health, damage, experience needed to level up, and reading error messages. Part two follows how a capybara's equipment moves between shops, inventory, and character, and uses diagrams to explain memory, ownership, and borrowing. Part three connects characters, equipment, and skills with structs, enums, and collections, so the capybara keeps its setup after respawning. Part four uses equipment matching, stock prices, and level thresholds to practice breaking down problems, estimating steps and temporary space, and applying the approach to LeetCode problems. Part eight lets readers choose between making a playable side-scrolling level and analyzing play records and fictional stock prices. The lessons, diagrams, examples, and quizzes are included with a single executable and can be read offline.

For each example, predict the result first, then press **Ctrl+R** to check it with the local Rust compiler. Examples marked “expected compile failure” show the original diagnostic, so you can find the relevant code by its line number. Each lesson has three to five questions; you can retry, and the index marks a lesson complete when all answers are correct. On restart, the app returns to the last reading or answering position. If your last position was in a retired lesson, an update opens lesson 00; quiz and exercise progress for lessons that remain in the index is kept.

The original course follows the teaching approach of the Brown experimental edition of the Rust Book, including read/write/own permissions, memory diagrams, and predicting compiler results. [Brown's teaching design](https://rust-book.cs.brown.edu/)

The app follows Omarchy’s language, theme, and text size settings. Choose Traditional Chinese to read the original lessons. All other language settings use English where available and fall back to Traditional Chinese for missing lesson files. Your reading position, quiz answers, and exercise drafts carry over when you switch languages.

## Build and install

Requirements: a C++20-capable compiler, CMake, Qt 6 (including Qt Quick Controls, Network, and D-Bus), Chinese fonts, and the Rust toolchain for running examples and tests.

```sh
bin/build
bin/test
cmake --install build --prefix ~/.local
```

After installation, search for **Ferris Step** in the Omarchy app launcher. Learning progress is written atomically as JSON to `~/.local/share/ferristep/progress.json`, or follows `XDG_DATA_HOME` when set. Single-file examples are compiled with the Rust 2021 edition in a temporary directory. The app first looks for `~/.cargo/bin/rustc`, then searches `PATH`.

## Keyboard controls

| Key | Action |
| --- | --- |
| J / ↓, K / ↑ | Next lesson, previous lesson |
| N, P | Next page, previous page in this lesson, including quiz questions |
| PgDn, PgUp | Scroll the lesson down, up |
| 1–4 | Choose an answer |
| Space | Turn page, confirm an answer, retry, or continue |
| Ctrl+R | Compile and run this page's example, view an expected compile error, or run and check an exercise |
| Ctrl+C | Copy selected text |
| ?, Esc | Toggle or close the keyboard-shortcut help |
| Q | Quit |

Drag or double-click to select lesson text, code, example output, or quiz text, then press **Ctrl+C** or choose Copy from the context menu. Code is copied as plain text; clicking a quiz option still selects it as an answer.

## Editing lessons

Lesson order and titles are listed in [lessons/index.json](lessons/index.json). Each `id` maps to a Markdown file and a JSON file with the same name. After adding or editing lessons, run `bin/test`, then reinstall.

- Each Markdown page starts with a level-two heading. A page break is a standalone `---` line. A page can contain one complete Rust program in a `rust` or `should_fail` code fence. C# and JavaScript comparisons use `csharp` and `javascript` fences and are for reading only. Memory diagrams can use a `text` fence or a Markdown table.
- A “Try it yourself” page can replace a `rust` or `should_fail` example with an exercise made of three code fences, in order. Write the prompt in Markdown first.
  - `exercise` is the starter program shown in the editor. Incomplete parts usually use `todo!()`.
  - `check` is the hidden check program. Write a `fn main()` that uses `assert_eq!` or `assert!` to verify the result. On Ctrl+R, the check program is appended to the reader's program and both are compiled and run together.
  - `solution` is a reference answer in the same form as the starter program. It becomes available through “Show solution” after the reader has run the exercise once.
- After examples and exercises run, the app adds explanations of common compiler warnings, errors, and reasons for runtime termination above the original English output. Original output spacing and alignment are preserved; it can be scrolled horizontally and copied.
- Quiz JSON is an array of three to five questions. Each question has a `prompt`, two to four `options`, a zero-based correct-answer index in `correct`, and an `explanation` shown after answering. Saved answers are matched by prompt and option text, so existing progress can still be recognized if options are reordered.
- The C++ backend, QML components, and UI string catalog are in [src/](src/). [tests/](tests/) reads the full embedded course, checks scoring and saved progress, drives a real window, compiles every example, and runs every program expected to succeed. Each exercise solution must pass its checks; the starter must either fail to compile or panic at runtime.

### Multi-file Cargo projects

A page can contain one `cargo`, `cargo should_fail`, or `cargo window` example, or a Cargo exercise. Start each file inside the fence with a standalone `// file: relative/path` line; the marker itself is not written to the file. Paths are relative to the project root. Each path component must start with an ASCII letter, digit, or underscore; periods and hyphens may also be used. The main fence must include a root `Cargo.toml`.

````markdown
```cargo
// file: Cargo.toml
[package]
name = "hello_steps"
version = "0.1.0"
edition = "2021"
// file: src/main.rs
mod greeting;

fn main() {
    println!("{}", greeting::HELLO);
}
// file: src/greeting.rs
pub const HELLO: &str = "Hello, Cargo!";
```
````

- `cargo` and `cargo should_fail` both run `cargo run`. With `cargo should_fail`, the example must produce a Rust compiler diagnostic.
- `cargo window` is for examples that open a window. The app starts it with `cargo run` and displays output while it runs. Close the game window or press “Stop” above the reading area. Lesson validation compiles these examples with `cargo build` only.
- Cargo exercises use `cargo exercise`, `cargo check`, and `cargo solution` in that order. The starter fence contains `Cargo.toml` and project files. The check fence adds files such as `tests/steps.rs` and must not overwrite starter files. The solution fence contains complete solutions for one or more starter files. Files listed in the solution fence can be edited; other starter files can be viewed. After the first check, the solution for the current file can be revealed.
- “Run tests” or Ctrl+R writes the draft and hidden checks into the project, then runs `cargo test`. Passing tests record progress. The output guide lists pass and failure counts and the names of failed tests.
- Projects are stored under `cargo/projects/` in Ferris Step's data directory and share `cargo/target/`. Cargo resolves packages from `Cargo.toml` and the included `Cargo.lock`, reusing the local cache. The first run may need network access; if a download fails, the app prompts you to check the connection and retry.
- By default, `bin/test` validates Cargo projects in lessons offline, including expected compile failures and exercise starters and solutions. Projects with crates.io or Git dependencies need `FERRISTEP_ONLINE_TESTS=1 bin/test`. See the complete [test fixture](tests/fixtures/cargo/cargo-demo.md).
