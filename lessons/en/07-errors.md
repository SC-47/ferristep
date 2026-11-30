## Find the line, then check the type

Capybara's attack is an `i32`, and defense should be an `i32` too. If you write defense as a decimal, the compiler catches the mismatch before the code runs. Press **Ctrl+R** to see the message.

```should_fail
fn main() {
    let attack: i32 = 5;
    let defense: i32 = 2.0;
    println!("Damage: {}", attack - defense);
}
```

A message from the compiler about a problem is called a **diagnostic**. `mismatched types` means the types don't line up. `main.rs:3:24` points to line 3, column 24, and the underline points to `2.0`. `expected i32` tells you Rust needs an integer there. `found floating-point number` tells you what it got. The game needs a defense of 2 as a whole number, so change `2.0` to `2`.

---

## Find the first value that goes wrong

Sometimes code runs but gives an answer that breaks a game rule. Capybara already has 12 XP, so no more battles are needed. Suppose the program asks “Should we fight again?” with `while xp <= 12`, and each battle still adds 4 XP. Write down the values at each step and look for the first one that doesn't match the rules.

| Step | XP | Battles fought | Condition result |
| --- | --- | --- | --- |
| First check of `xp <= 12` | 12 | 0 | true |
| After the first iteration | 16 | 1 | |
| Check `xp <= 12` again | 16 | 1 | false |

> ⚠️ Intuition trap
>
> A program can run every step as written and still get the game rules wrong. At 12 XP, the first condition should be false. That first `true` is what leads to 16 XP and an extra battle.

Change `<=` to `<` and the first check gives false. Use an assertion from lesson 06 to check that starting with 12 XP takes zero battles. Now you'll catch this mistake if it comes back when you change the formula.

---

## What you can take with you

Following steps in order, naming values, choosing based on conditions, repeating steps, and organizing them into functions all carry over to other languages. When you try a new language, look for how it expresses each idea.

In Rust, names declared with `let` can't be reassigned by default. Add `mut` when a value needs to change. Rust also checks types during compilation, so it catches a decimal where an `i32` was expected.

---

## Project — Adventure calculator

Put two game rules together into a little calculator. This time, the check supplies numbers through parameters so it can try different adventure scenarios.

- In `hp_after_hits`, subtract `defense` from `attack` to get damage per hit, with a minimum of 0. Start at `hp` and take that damage `hits` times. Stop health from going below 0 after each hit.
- In `battles_needed`, start at the current `xp` and add `gain` XP per battle (at least 1). Count the battles needed to reach 12 XP.

First work it out by hand. How much health is left after taking two hits of 3 damage from a starting health of 12? How many battles does it take to reach 12 XP from zero if each one gives 4 XP? Fill both `todo!()` blanks and press **Ctrl+R** to check.

```exercise
fn hp_after_hits(mut hp: i32, attack: i32, defense: i32, hits: i32) -> i32 {
    todo!()
}

fn battles_needed(mut xp: i64, gain: i64) -> i32 {
    todo!()
}
```

```check
fn main() {
    assert_eq!(hp_after_hits(12, 5, 2, 2), 6);
    assert_eq!(hp_after_hits(12, 5, 2, 4), 0);
    assert_eq!(hp_after_hits(5, 5, 2, 2), 0);
    assert_eq!(hp_after_hits(12, 1, 2, 2), 12);
    assert_eq!(battles_needed(0, 4), 3);
    assert_eq!(battles_needed(9, 2), 2);
    assert_eq!(battles_needed(12, 4), 0);
}
```

```solution
fn hp_after_hits(mut hp: i32, attack: i32, defense: i32, hits: i32) -> i32 {
    let difference = attack - defense;
    let damage = if difference < 0 { 0 } else { difference };
    for hit in 0..hits {
        let remaining = hp - damage;
        hp = if remaining < 0 { 0 } else { remaining };
        println!("After hit {}, health remaining: {hp}", hit + 1);
    }
    hp
}

fn battles_needed(mut xp: i64, gain: i64) -> i32 {
    let mut battles = 0;
    while xp < 12 {
        xp = xp + gain;
        battles = battles + 1;
    }
    println!("{battles} battles to go");
    battles
}
```

---

## Try it yourself

The base attack is an `f64` written as 5.0, but the damage rule uses integers. Replace `todo!()` on the `attack` line with `base_attack`, then press **Ctrl+R** to see where the type error points. Fix the type and value of `base_attack` so it fits into `attack`. The damage formula already keeps damage at or above 0.

The second blank asks whether another battle is needed. Work out the count starting from 8 XP and again from 12 XP. Then fix the condition `xp <= 12`, which counts one battle too many. Press **Ctrl+R** to check a normal hit, zero damage, and the level-up threshold.

```exercise
fn damage(defense: i32) -> i32 {
    let base_attack: f64 = 5.0;
    let attack: i32 = todo!();
    let difference = attack - defense;
    if difference < 0 {
        0
    } else {
        difference
    }
}

fn battles_to_level(mut xp: i64) -> i32 {
    let mut battles = 0;
    while todo!() {
        xp = xp + 4;
        battles = battles + 1;
    }
    battles
}
```

```check
fn main() {
    assert_eq!(damage(2), 3);
    assert_eq!(damage(5), 0);
    assert_eq!(damage(6), 0);
    assert_eq!(battles_to_level(8), 1);
    assert_eq!(battles_to_level(12), 0);
}
```

```solution
fn damage(defense: i32) -> i32 {
    let base_attack: i32 = 5;
    let attack: i32 = base_attack;
    let difference = attack - defense;
    if difference < 0 {
        0
    } else {
        difference
    }
}

fn battles_to_level(mut xp: i64) -> i32 {
    let mut battles = 0;
    while xp < 12 {
        xp = xp + 4;
        battles = battles + 1;
    }
    battles
}
```
