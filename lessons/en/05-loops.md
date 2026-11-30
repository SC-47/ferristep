## Repeat something three times

A **loop** repeats a set of instructions. Each trip through it is an iteration. To find out how much XP you get from three battles, use a `for` loop with a fixed number of iterations.

```rust
fn main() {
    let mut xp: i64 = 0;
    for battle in 0..3 {
        xp = xp + 4;
        println!("Battle {battle}, total XP: {xp}");
    }
}
```

`0..3` is a **range**. It starts at 0 and stops just before 3. Each time around, `battle` gets the next number from the range, and Rust runs the code inside the braces.

> ⚠️ Intuition trap
>
> If someone says “count from 0 to 3”, you'd probably say 3 out loud. Rust's `0..3` gives you 0, 1, and 2. That's three battles, for a total of 12 XP.

---

## Keep going until you hit the target

Starting at 1 XP, how many more battles does Capybara need to level up? `while` checks a condition before each iteration. If the answer is true, the loop runs another round. If it's false, the program continues after the closing brace.

```rust
fn main() {
    let mut xp: i64 = 1;
    let mut battles = 0;
    while xp < 12 {
        xp = xp + 4;
        battles = battles + 1;
    }
    println!("{battles} battles, total XP: {xp}");
}
```

XP goes up to 5, then 9, then 13. The goal is met after battle three. Would the loop run at all if Capybara started with 12 XP?

---

## Decide when to stop

`loop` repeats indefinitely. Use `break` to leave it and continue after the closing brace. Here, check at the start of each iteration whether Capybara already has enough XP to stop. When you only need to do something if a condition is true, you can write an `if` without an `else`.

```rust
fn main() {
    let mut xp: i64 = 8;
    loop {
        if xp >= 12 {
            break;
        }
        xp = xp + 4;
    }
    println!("XP at the target: {xp}");
}
```

Imagine returning to the top of `loop` with `xp` already at 12. Where will `break` stop Capybara from fighting again?

---

## Skip just one iteration

Capybara visits spots 0, 1, and 2. Spot 1 has no monster, and each of the other spots gives 4 XP. Use `continue` to skip the rest of this iteration and let `for` fetch the next spot.

```rust
fn main() {
    let mut xp: i64 = 0;
    for spot in 0..3 {
        if spot == 1 {
            continue;
        }
        xp = xp + 4;
    }
    println!("Total XP: {xp}");
}
```

> ⚠️ Intuition trap
>
> “Skip” might sound like you're done for the day. `continue` only skips the rest of the current iteration, so Capybara still visits spot 2. To leave the whole loop, use `break`.

---

## Try it yourself

Replace `todo!()` with the steps for counting battles. While the current `xp` is below 12, fight another battle for 4 XP. Track the number of battles in `battles` and return it on the last line. The check covers hitting the target exactly, overshooting it, and starting at the target.

```exercise
fn battles_to_level(mut xp: i64) -> i32 {
    let mut battles = 0;
    todo!();
    battles
}
```

```check
fn main() {
    assert_eq!(battles_to_level(0), 3);
    assert_eq!(battles_to_level(9), 1);
    assert_eq!(battles_to_level(12), 0);
}
```

```solution
fn battles_to_level(mut xp: i64) -> i32 {
    let mut battles = 0;
    while xp < 12 {
        xp = xp + 4;
        battles = battles + 1;
    }
    battles
}
```
