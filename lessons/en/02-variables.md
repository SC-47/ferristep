## Give a value a name

The character's name, “Capybara”, is a **value**, a piece of data the program can use. Use `let` to give that value a name in the code. This named place for a value is called a **variable**.

```rust
fn main() {
    let name = "Capybara";
    println!("{name}");
}
```

`let name = "Capybara";` puts the value `"Capybara"` in `name`. The `{name}` in the message is replaced with whatever value `name` currently holds. What would it display if you changed the value on the right to “Chestnut”?

---

## Keep track of health and a key

**Health** measures how much damage the character can take. Capybara has at most 12 health points. At first there's no key, so we'll use `false`. Once Capybara finds it, we can use `true`.

```rust
fn main() {
    let max_hp = 12;
    let has_key = false;
    println!("Maximum health: {max_hp}");
    println!("Has the key? {has_key}");
}
```

`max_hp` is the variable's name and `12` is its value. A variable declared with plain `let` can't be reassigned by default, which suits a fixed health limit.

---

## Update health one step at a time

Capybara takes 3 damage and then recovers 2 health. Use `let mut` to make a variable you can update. To give it a new value, put the calculation on the right of `=` and the variable on the left. This is called **assignment**.

> ⚠️ Intuition trap
>
> In math, the equals sign says both sides are equal. In `hp = hp - 3;`, Rust uses the old health on the right to calculate 9, then stores 9 in the variable on the left.

```rust
fn main() {
    let mut hp = 12;
    hp = hp - 3;
    println!("{hp}");
    hp = hp + 2;
    println!("{hp}");
}
```

Starting at 12, write down the health after each update. Press **Ctrl+R** to check.

---

## Try it yourself

Replace both instances of `todo!()` with calculations. Take away 3 health first, then add back 2. Use the current health for each step and keep the final line `hp` in place. The check verifies the final health and the original limit.

```exercise
fn max_hp() -> i32 {
    12
}

fn after_hit_and_heal() -> i32 {
    let mut hp = max_hp();
    hp = todo!();
    hp = todo!();
    hp
}
```

```check
fn main() {
    assert_eq!(after_hit_and_heal(), 11);
    assert_eq!(max_hp(), 12);
}
```

```solution
fn max_hp() -> i32 {
    12
}

fn after_hit_and_heal() -> i32 {
    let mut hp = max_hp();
    hp = hp - 3;
    hp = hp + 2;
    hp
}
```
