## Read the parameters, return value, and failure cases first

When Capybara types in a level, the game receives text. Lesson 16 used `parse` to read text as a number. Open the standard library docs, find the calling style in the `str::parse` example, then follow the `u32` text-conversion notes to find the input limits. [`str::parse`](https://doc.rust-lang.org/std/primitive.str.html#method.parse) and [`u32` text conversion](https://doc.rust-lang.org/std/primitive.u32.html#impl-FromStr-for-u32)

| What to confirm | The answer in this lesson |
| --- | --- |
| Which value do you call it on? | Call `text.parse()` on the string you want to read |
| How do you say what to read it as? | Use `text.parse::<u32>()`, or let Rust infer `u32` from the return type |
| What does it return? | A `Result`: a number on success, a `ParseIntError` on failure |
| Which inputs fail? | For example, extra spaces, a typo, or a number too big for a `u32` |

`"12"` reads as 12, but `" 12 "` fails. If your game's rules accept spaces around the number, call `trim()` first to get a string slice without the surrounding spaces, then hand it to `parse()`.

---

## Finding a feature isn't enough: match the version too

To turn character data into text that can be saved, you can use code someone else has already packaged. A package you depend on is called a **dependency**, and it goes under `[dependencies]` in `Cargo.toml`. Write down what you need first, then read the package's features, examples, and error notes.

| What you need this time | What to pick |
| --- | --- |
| Tell Rust which structs can be converted | `serde` with the `derive` feature |
| Record field names and values as text | `serde_json`, whose output format is called JSON |
| Read that text back into the original struct | `serde_json::from_str`; check the type you name and the input format |

When choosing a package, also look at which Rust versions it supports, its license, and whether anyone has maintained it recently. Cargo picks a usable version from your settings and records the version it actually chose in `Cargo.lock`. For example, `"1"` accepts compatible 1.x versions. [Cargo's dependency version rules](https://doc.rust-lang.org/cargo/reference/specifying-dependencies.html)

> ⚠️ Intuition trap
>
> A function name showing up in the docs doesn't guarantee the version you installed has it. Check `Cargo.lock` first and switch docs.rs to the matching version. If an example needs a feature turned on, turn it on in the config file too.

---

## Turn character data into text and read it back

`#[derive(...)]` asks Rust to generate the abilities named in the parentheses for your struct. For now, just use the ready-made recipe: `Serialize` lets the fields be written out, and `Deserialize` lets them be read back in. `features = ["derive"]` in the config turns this on.

`to_string` borrows the character data and returns a `Result`. `from_str` borrows the JSON text, and here `restored: Profile` tells it which struct to read back. A missing required field, or a number written as a string, gives an error. The example prepares its own input, so it uses `unwrap()` to demand success and then checks the fields. The first run may need the network to download packages. [`to_string`](https://docs.rs/serde_json/1/serde_json/fn.to_string.html) and [`from_str`](https://docs.rs/serde_json/1/serde_json/fn.from_str.html)

```cargo
// file: Cargo.toml
[package]
name = "capybara_game"
version = "0.1.0"
edition = "2021"

[dependencies]
serde = { version = "1", features = ["derive"] }
serde_json = "1"
// file: src/main.rs
use serde::{Deserialize, Serialize};

#[derive(Serialize, Deserialize)]
struct Profile {
    name: String,
    level: u32,
}

fn main() {
    let capybara = Profile { name: String::from("Capybara"), level: 2 };
    let text = serde_json::to_string(&capybara).unwrap();
    println!("{text}");

    let restored: Profile = serde_json::from_str(&text).unwrap();
    assert_eq!(restored.name, capybara.name);
    assert_eq!(restored.level, capybara.level);
}
```

---

## Try it yourself

The level field allows spaces around the number. Finish `read_level`: trim the spaces, then use `parse` to read a `u32`. Keep the failure result instead of guessing a default level. `std::num::ParseIntError` is the integer-conversion error type from the docs. Press **Ctrl+R** to check. This page only uses the standard library.

```cargo exercise
// file: Cargo.toml
[package]
name = "capybara_game"
version = "0.1.0"
edition = "2021"
// file: src/lib.rs
use std::num::ParseIntError;

pub fn read_level(text: &str) -> Result<u32, ParseIntError> {
    todo!()
}
```

```cargo check
// file: tests/level.rs
use capybara_game::read_level;

#[test]
fn reads_integer_with_optional_spacing() {
    assert_eq!(read_level("3"), Ok(3));
    assert_eq!(read_level("  12\n"), Ok(12));
}

#[test]
fn reports_invalid_numbers() {
    for text in ["orange", "1 2", "", "-1", "4294967296"] {
        assert!(read_level(text).is_err());
    }
}
```

```cargo solution
// file: src/lib.rs
use std::num::ParseIntError;

pub fn read_level(text: &str) -> Result<u32, ParseIntError> {
    text.trim().parse()
}
```
