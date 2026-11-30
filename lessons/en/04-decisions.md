## How many berries fit in each bag?

Capybara picked 5 berries to divide evenly between 2 bags. Guess how many whole berries go in each bag, then press **Ctrl+R**.

```rust
fn main() {
    let berries: i32 = 5;
    println!("{} berries per bag", berries / 2);
}
```

> ⚠️ Intuition trap
>
> On paper, 5 divided by 2 is 2.5. When Rust divides two integers with `/`, the result is an integer too. It drops the fractional part, so each bag gets 2 berries.

---

## What's left over?

With 2 berries in each bag, you've used 4 and have 1 left. The **remainder** is what is left over after integer division. In Rust, calculate it with `%`.

```rust
fn main() {
    let berries = 5;
    println!("{} berries left", berries % 2);
}
```

An empty `{}` in a `println!` message is a spot for the value calculated after the comma. If you started with just 4 berries, how many would the message say are left?

---

## Compare two values

A **condition** is a question with a true-or-false answer. Capybara needs 12 XP to level up. Compare the current XP with that threshold. `>` asks whether it's higher, `>=` asks whether it's at least as high, and `==` asks whether it's exactly equal.

```rust
fn main() {
    let xp: i64 = 12;
    println!("More than 12? {}", xp > 12);
    println!("At least 12? {}", xp >= 12);
    println!("Exactly 12? {}", xp == 12);
}
```

> ⚠️ Intuition trap
>
> In everyday speech, “passing the cutoff” might include hitting it exactly. The `>` comparison gives `false` at exactly 12 XP. Use `>=` if 12 XP should be enough to level up.

---

## Pick a result based on a condition

Capybara has 12 health. An attack of 5 gets reduced by 2 defense, so it deals 3 damage. Subtract that damage, then make sure the remaining health bottoms out at zero.

```rust
fn main() {
    let hp = 12;
    let damage = 5 - 2;
    let remaining = hp - damage;
    let next_hp = if remaining < 0 {
        0
    } else {
        remaining
    };
    println!("Health remaining: {next_hp}");
}
```

`<` means “less than” and `<=` means “less than or equal to”. If the condition after `if` is true, Rust takes the first branch. Otherwise, it takes the `else` branch. Code inside braces is called a **block**. Leave off the semicolon on the block's last expression and it supplies a value. Here, the chosen block supplies the value for `next_hp`.

What will it display if you change `hp` to 2?

---

## Try it yourself

Replace `todo!()` with the rule for taking damage. Subtract the actual `damage` from the current `hp`. Then use `if` to pick a result that never goes below zero. The check covers a normal hit, a hit that uses up all the health, and a hit that does more damage than the health available.

```exercise
fn remaining_hp(hp: i32, damage: i32) -> i32 {
    todo!()
}
```

```check
fn main() {
    assert_eq!(remaining_hp(12, 3), 9);
    assert_eq!(remaining_hp(3, 3), 0);
    assert_eq!(remaining_hp(2, 3), 0);
}
```

```solution
fn remaining_hp(hp: i32, damage: i32) -> i32 {
    let remaining = hp - damage;
    if remaining < 0 {
        0
    } else {
        remaining
    }
}
```
