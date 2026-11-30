## Use types to describe values

A **type** tells you what kind of data a value is and which values fit. You can write the type explicitly with `let name: Type = value;`. The type goes after the colon.

```rust
fn main() {
    let hp: i32 = 12;
    let damage_adjustment: i32 = -2;
    println!("Health: {hp}, damage adjustment: {damage_adjustment}");
}
```

`i32` is a **signed integer** type. Integers have no fractional part, and signed means they can be negative, zero, or positive. A damage adjustment from defense could be `-2`, for example. Even starting health of `-2` fits in an `i32`. It's up to the game rules to rule out negative health.

---

## Integers have limits

Capybara starts with 0 **experience points**, or XP, and earns 4 for each monster defeated. Imagine adding up XP over a lifetime of adventures. To test that, you can start with a very large value.

```rust
fn main() {
    let lifetime_xp: i64 = 3_000_000_000;
    println!("Lifetime XP: {lifetime_xp}");
}
```

An `i32` holds values from −2,147,483,648 to 2,147,483,647. An `i64` is also signed, but its range is wider and fits 3 billion. Underscores make the digits easier to group. `3_000_000_000` and `3000000000` are the same number.

> ⚠️ Intuition trap
>
> On paper you can keep adding digits. Each Rust integer type has a minimum and a maximum. Pick a wider type if your value goes past the limit. Adding underscores just makes the number easier to read.

---

## Move half a tile

Capybara moves half a tile to the right. Use `f64`, a **floating-point** type, to hold a value with a fractional part. Here, `0.5` means half a tile.

> ⚠️ Intuition trap
>
> In your head, 1 plus 0.5 is naturally 1.5. Rust rejects addition between a value already typed as `i32` and an `f64`. To do this calculation with fractions, write the starting point as `1.0` and use `f64` for both values.

```rust
fn main() {
    let start: f64 = 1.0;
    let step: f64 = 0.5;
    let position: f64 = start + step;
    println!("{position}");
}
```

---

## Store a true-or-false answer

`bool` is the **Boolean** type. It holds either `true` or `false`. Capybara starts without a key, so use `false`.

```rust
fn main() {
    let has_key: bool = false;
    println!("Has the key? {has_key}");
}
```

---

## Mark the map with one character

Use `char` to store a **single character**, such as a letter, punctuation mark, or Chinese character. Put it in straight single quotes. We'll mark Capybara's spot on the map with a “C”.

```rust
fn main() {
    let marker: char = 'C';
    println!("Map marker: {marker}");
}
```

---

## Use usize for sizes and positions

Capybara's path has 8 tiles, numbered from 0. Rust often uses `usize` for sizes and positions. It can hold zero and positive whole numbers.

```rust
fn main() {
    let tiles: usize = 8;
    let start_tile: usize = 0;
    println!("{tiles} tiles, starting at tile {start_tile}");
}
```

There are 8 tiles, and the starting tile is numbered 0. Their names tell you what each number means, even though the types match.

---

## Try it yourself

Replace each `_` after an arrow with a suitable type, then replace each `todo!()` with the requested value. The damage adjustment is negative 2, the move is half a tile, Capybara has no key, and the test value for lifetime XP is 3 billion. The checks verify both the values and the types.

```exercise
fn damage_adjustment() -> _ { todo!() }

fn movement() -> _ { todo!() }

fn has_key() -> _ { todo!() }

fn lifetime_xp() -> _ { todo!() }
```

```check
fn main() {
    let adjustment: i32 = damage_adjustment();
    let movement: f64 = movement();
    let key: bool = has_key();
    let xp: i64 = lifetime_xp();
    assert_eq!(adjustment, -2);
    assert_eq!(movement, 0.5);
    assert_eq!(key, false);
    assert_eq!(xp, 3_000_000_000);
}
```

```solution
fn damage_adjustment() -> i32 { -2 }

fn movement() -> f64 { 0.5 }

fn has_key() -> bool { false }

fn lifetime_xp() -> i64 { 3_000_000_000 }
```
