## Write down the number rules first

Lesson 06 used `assert_eq!` to check numbers. Now keep those checks in the project, so every time you tweak the Orange Dart and the Hot-Spring Towel Cape you can rerun the same cases.

| Case | Result worked out by hand |
| --- | --- |
| 8 attack against 3 defense | 5 damage |
| Attack exactly equal to defense | 0 damage |
| 3 attack against 8 defense | 0 damage |
| Healing 5 from 18 HP, with a cap of 20 | Back to 20 |

Work out the answer from the requirement first, then write the assertion. The last row crosses the cap. Testing only 10 HP healing 5 would never show it.

> ⚠️ Intuition trap
>
> If the program computes -5 damage and you fill in -5 as the expected value, the test will accept the original mistake. The expected value comes from the game's rules.

---

## Use cargo test to see which rule failed

`#[test]` marks the function below it as a test. `cargo test` calls these functions, and when an assertion fails it lists the test name and location. `tests/health.rs` in the project root calls the public functions of `src/lib.rs`, just like a separate program of users would.

| Same test | Left side of the assertion (actual) | Right side (expected) | Result |
| --- | --- | --- | --- |
| Cap the HP first, then add the healing | 23 | 20 | FAILED |
| Cap the total at the limit | 20 | 20 | ok |

Switch to `tests/health.rs` to see the test. First press **Ctrl+R** to reproduce the failure and look for `healing_stops_at_limit`. Then edit `src/lib.rs` so the cap applies to the sum after adding. Hint: `.min(limit)` takes the smaller of two values. All the numbers are small non-negative integers. Run it again and find the pass count in the output.

```cargo exercise
// file: Cargo.toml
[package]
name = "capybara_game"
version = "0.1.0"
edition = "2021"
// file: src/lib.rs
pub fn heal(hp: u32, amount: u32, limit: u32) -> u32 {
    hp.min(limit) + amount
}
// file: tests/health.rs
use capybara_game::heal;

#[test]
fn healing_stops_at_limit() {
    assert_eq!(heal(18, 5, 20), 20);
}
```

```cargo check
// file: tests/health_cases.rs
use capybara_game::heal;

#[test]
fn heals_below_limit() {
    assert_eq!(heal(10, 5, 20), 15);
}

#[test]
fn respects_exact_limit_and_other_limits() {
    assert_eq!(heal(15, 5, 20), 20);
    assert_eq!(heal(7, 5, 10), 10);
}
```

```cargo solution
// file: src/lib.rs
pub fn heal(hp: u32, amount: u32, limit: u32) -> u32 {
    (hp + amount).min(limit)
}
```

---

## Try it yourself

The game only lets players level up from level 1 or level 2. The requirement: level 1 needs 100 XP, level 2 needs 200 XP, and any other level returns `None`. Turn that requirement into one check that returns `true` only if the answers for levels 1 and 2 are right and both boundaries, 0 and 3, return `None`.

`cost` is a function passed in. `fn(u32) -> Option<u32>` means it takes a `u32` and hands back a result that might hold an XP amount. Write `follows_level_rules` once, and you can judge different versions of the formula against the same requirement. Press **Ctrl+R** and the tests will hand you one correct formula and several broken ones.

```cargo exercise
// file: Cargo.toml
[package]
name = "capybara_game"
version = "0.1.0"
edition = "2021"
// file: src/lib.rs
pub fn follows_level_rules(cost: fn(u32) -> Option<u32>) -> bool {
    todo!()
}
```

```cargo check
// file: tests/level_cost.rs
use capybara_game::follows_level_rules;

#[test]
fn accepts_correct_costs() {
    assert!(follows_level_rules(|level| match level {
        1 | 2 => Some(100 * level),
        _ => None,
    }));
}

#[test]
fn catches_wrong_cost_or_boundary() {
    assert!(!follows_level_rules(|level| match level {
        1 | 2 => Some(100),
        _ => None,
    }));
    assert!(!follows_level_rules(|level| match level {
        0..=2 => Some(100 * level),
        _ => None,
    }));
    assert!(!follows_level_rules(|level| match level {
        1..=3 => Some(100 * level),
        _ => None,
    }));
}
```

```cargo solution
// file: src/lib.rs
pub fn follows_level_rules(cost: fn(u32) -> Option<u32>) -> bool {
    cost(0) == None && cost(1) == Some(100) && cost(2) == Some(200) && cost(3) == None
}
```
