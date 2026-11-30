## A slot can hold gear or be empty

Capybara takes off the Hot-Spring Towel Cape, so the cloak slot is empty. Rust has a built-in enum called `Option` for values that might be missing. Write `Some(value)` when there's a value and `None` when there isn't. In `Option<String>`, the angle brackets tell you the type of the value when it's present.

```rust
fn show_cloak(cloak: Option<String>) {
    match cloak {
        Some(name) => println!("Cloak slot: {name}"),
        None => println!("The cloak slot is empty"),
    }
}

fn main() {
    show_cloak(Some(String::from("Hot-Spring Towel Cape")));
    show_cloak(None);
}
```

Lesson 15 used a pattern to pull the countdown out of a reviving state. Here, use the same idea to pull a gear name out of `Some`.

> ⚠️ Intuition trap
>
> An upgrade level can be left blank or explicitly set to 0. A `u32` holds zero and positive whole numbers, so it suits the level. With `Option<u32>`, `None` means it was left blank and `Some(0)` means the player entered 0.

---

## Reading a number can fail

The shop lets the player type an upgrade level for the Orange Dart. `text.parse()` tries to read that text as a value of the requested type. In lesson 12, `as` converted a number from one type to another. Here, Rust has to read the characters to get a number and handle text it can't read as one.

`Result` is another built-in enum. A `Result<u32, ParseIntError>` returns `Ok(number)` with a `u32` on success or `Err(error)` with a parsing error on failure. The `use` line at the top lets you refer to Rust's error type by the short name `ParseIntError`. The type after the colon tells `parse` what kind of number to read.

```rust
use std::num::ParseIntError;

fn main() {
    for text in ["0", "3", "orange"] {
        let level: Result<u32, ParseIntError> = text.parse();
        match level {
            Ok(number) => println!("Upgrade level: {number}"),
            Err(error) => println!("Couldn't read the level: {error}"),
        }
    }
}
```

Guess which branch “0” and “orange” will take. If you replace the `match` with `let number = level.unwrap();`, success gives `number` its value, and failure stops the program. Calling `unwrap()` on an `Option` with `None` also stops the program. Save it for places where you know there's a value or for tests that deliberately require success. Use `match` to handle the player's input here.

---

## Return an error early with a question mark

Once the shop has the level, it charges a base price of 6 coins plus 2 coins per level. Use `u64` for the price. It holds larger nonnegative integers, so the calculation fits for any `u32` level.

Put `?` after the parse result. On success, it takes the number out of `Ok` and keeps going. On `Err`, it leaves the function early, like `return` in lesson 06, and passes the error back to the caller. The error type is the same in this example.

```rust
use std::num::ParseIntError;

fn quote(text: &str) -> Result<u64, ParseIntError> {
    let level: u32 = text.parse()?;
    Ok(6 + 2 * level as u64)
}

fn main() {
    match quote("3") {
        Ok(coins) => println!("That costs {coins} coins"),
        Err(error) => println!("Please enter the level again: {error}"),
    }
}
```

> ⚠️ Intuition trap
>
> The question mark might look like it asks whether to use a default. Change `"3"` to `"orange"` and run the example. `quote` returns the error to `main` and never reaches the price calculation.

---

## Try it yourself

Complete `read_level`. The input is an `Option<&str>` because the player may or may not enter a level. Return `Ok(None)` if nothing was entered. If there is text, try parsing it, use `?` to return errors early, and return `Ok(Some(number))` on success. The outer `Result` tells you whether reading failed. The inner `Option` tells you whether a level was supplied. An input of `Some("")` counts as supplied text and fails to parse as a number.

```exercise
use std::num::ParseIntError;

fn read_level(input: Option<&str>) -> Result<Option<u32>, ParseIntError> {
    todo!()
}
```

```check
fn main() {
    assert_eq!(read_level(None), Ok(None));
    assert_eq!(read_level(Some("0")), Ok(Some(0)));
    assert_eq!(read_level(Some("4")), Ok(Some(4)));
    for input in ["orange", "", "-1"] {
        let failed = match read_level(Some(input)) {
            Err(_) => true,
            Ok(_) => false,
        };
        assert_eq!(failed, true);
    }
}
```

```solution
use std::num::ParseIntError;

fn read_level(input: Option<&str>) -> Result<Option<u32>, ParseIntError> {
    match input {
        None => Ok(None),
        Some(text) => {
            let level: u32 = text.parse()?;
            Ok(Some(level))
        }
    }
}
```
