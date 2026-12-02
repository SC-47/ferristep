## Give the number calculator its own project

Lesson 01 compiled first, then ran. Now put the opening line and the number calculations into one project, managed by Rust's project tool, Cargo. Cargo reads the settings, finds the program's entry point, and then calls the Rust compiler.

In a terminal, run this in the folder where you want to keep the project:

```text
cargo new --bin capybara_game
cd capybara_game
```

`--bin` creates a project you can run. The second line moves the terminal into the new folder. Ferris Step has already prepared the project for this page, so you can go straight to looking at the files and running it.

| File | Purpose |
| --- | --- |
| `Cargo.toml` | The project settings. Under `[package]` are the name, the version, and the Rust language edition |
| `src/main.rs` | The program's entry file. When it runs, it starts from the `main` inside |

The program that the project settings describe is called a package. The unit of code the Rust compiler builds in one go is called a **crate**. This package has just one crate for now, starting from `src/main.rs`. If you split the code into more files later, they can still belong to the same crate.

---

## Check first, then see the opening

In the project folder in a terminal, `cargo check` runs the type checks and other compile checks. To build and run the game, use `cargo run`. In Ferris Step, pressing **Ctrl+R** runs this page's project. Switch between `Cargo.toml` and `src/main.rs`, and find the name each one uses.

> ⚠️ Intuition trap
>
> A successful `cargo check` only means this round of checks passed. To see what `println!` actually prints, you still have to run the program. The name on the screen is decided by the program, and it can differ from the project name in the settings.

```cargo
// file: Cargo.toml
[package]
name = "capybara_game"
version = "0.1.0"
edition = "2021"
// file: src/main.rs
fn opening() -> String {
    let hp = 15 + 5;
    format!("Capybara's Hot-Spring Expedition | Starting HP {hp}")
}

fn main() {
    println!("{}", opening());
}
```

If you put lesson 06's formula in a function, the opening can call it. If the formula's return type is wrong, you can trace the problem from the file name and line number in the diagnostic, just as in lesson 07.

---

## Try it yourself

In `src/lib.rs`, finish `opening` so it uses the name and health passed in to build a line like "Capybara's Hot-Spring Expedition | Starting HP 20". Keep the spaces around the vertical bar `|`, and the space before the number. Try using `format!` with two values.

`src/lib.rs` is the entry point a Cargo project can share. Here the opening function goes into a separate crate, so `src/main.rs` and the tests can both call it as `capybara_game::opening`. Keep the `pub` in front of the function for now, and lesson 44 will take it apart. Press **Ctrl+R** to check different names and health values.

```cargo exercise
// file: Cargo.toml
[package]
name = "capybara_game"
version = "0.1.0"
edition = "2021"
// file: src/main.rs
fn main() {
    println!("{}", capybara_game::opening("Capybara's Hot-Spring Expedition", 20));
}
// file: src/lib.rs
pub fn opening(name: &str, hp: u32) -> String {
    todo!()
}
```

```cargo check
// file: tests/opening.rs
use capybara_game::opening;

#[test]
fn shows_title_and_health() {
    assert_eq!(opening("Capybara's Hot-Spring Expedition", 20), "Capybara's Hot-Spring Expedition | Starting HP 20");
    assert_eq!(opening("Orange Trail", 0), "Orange Trail | Starting HP 0");
}
```

```cargo solution
// file: src/lib.rs
pub fn opening(name: &str, hp: u32) -> String {
    format!("{name} | Starting HP {hp}")
}
```
