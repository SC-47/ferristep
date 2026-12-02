## Keep the character, the gear, and the rules apart

Lesson 14 used methods to change a character's data. As a project grows longer, you can put related code into a named block called a **module**. For example, `mod player { … }` writes out a whole module in place, while `mod player;` declares the module and lets Rust go find its contents.

This lesson's three declarations are written in `src/main.rs`, so Rust looks in the same folder for `player.rs`, `gear.rs`, and `balance.rs`. The three of them and `main.rs` are compiled together into one crate.

> ⚠️ Intuition trap
>
> Even after you put `player.rs` in `src`, you still have to write `mod player;`. The module declaration decides where this file gets connected in.

---

## Protect health with public methods

`pub` opens an item up to code that can reach it. Switch to the file and look at `Player`. The struct itself is public, but the `hp` field can still be used directly only by code inside the player module. Other modules work with it through `new`, `hp`, and `take_hit`. First work out the damage from an 8-point attack minus 3 points of defense, then press **Ctrl+R**.

```cargo
// file: Cargo.toml
[package]
name = "capybara_game"
version = "0.1.0"
edition = "2021"
// file: src/main.rs
mod balance;
mod gear;
mod player;

use player::Player;

fn main() {
    let mut capybara = Player::new();
    let hit = balance::damage(gear::DART_POWER, gear::CAPE_DEFENSE);
    capybara.take_hit(hit);
    println!("Capybara has {} HP left", capybara.hp());
}
// file: src/player.rs
pub struct Player {
    hp: i32,
}

impl Player {
    pub fn new() -> Self {
        Self { hp: 20 }
    }

    pub fn hp(&self) -> i32 {
        self.hp
    }

    pub fn take_hit(&mut self, damage: i32) {
        self.hp = (self.hp - damage.max(0)).max(0);
    }
}
// file: src/gear.rs
pub const DART_POWER: i32 = 8; // Weapon: Orange Dart
pub const CAPE_DEFENSE: i32 = 3; // Gear: Hot-Spring Towel Cape
// file: src/balance.rs
pub fn damage(power: i32, defense: i32) -> i32 {
    (power - defense).max(0)
}
```

`const` is a fixed value with a name. Once the numbers and the health operations are separated, adjusting the Hot-Spring Towel Cape's defense only means editing `gear.rs`. The numbers in the example are small, and `.max(0)` takes the larger of the original value and zero, which sets the floor for damage and health at zero.

---

## Let the compiler point out the field boundary

Press **Ctrl+R** to see the diagnostic for `main.rs`. Even though `Player` is public, the `hp` field has its own visibility setting. Keeping the right to write the field inside the player module lets `take_hit` guard the health floor on every update.

```cargo should_fail
// file: Cargo.toml
[package]
name = "capybara_game"
version = "0.1.0"
edition = "2021"
// file: src/main.rs
mod player;

fn main() {
    let mut capybara = player::Player::new();
    capybara.hp = -3;
}
// file: src/player.rs
pub struct Player {
    hp: i32,
}

impl Player {
    pub fn new() -> Self {
        Self { hp: 20 }
    }
}
```

---

## Try it yourself

This time the entry point comes from lesson 43's `src/lib.rs`. Keep the `player` module and the `hp` field private. In `player.rs`, add a public `take_hit` so that `hp_after_hit` in `lib.rs` can call it. Treat negative damage as zero, with health never going below zero, and use small integers for the damage as on the previous page. Press **Ctrl+R** to check.

```cargo exercise
// file: Cargo.toml
[package]
name = "capybara_game"
version = "0.1.0"
edition = "2021"
// file: src/lib.rs
mod player;

use player::Player;

pub fn hp_after_hit(damage: i32) -> i32 {
    let mut capybara = Player::new();
    capybara.take_hit(damage);
    capybara.hp()
}
// file: src/player.rs
pub struct Player {
    hp: i32,
}

impl Player {
    pub fn new() -> Self {
        Self { hp: 20 }
    }

    pub fn hp(&self) -> i32 {
        self.hp
    }

    // Add take_hit here.
}
```

```cargo check
// file: tests/player.rs
#[test]
fn respects_health_limits() {
    assert_eq!(capybara_game::hp_after_hit(5), 15);
    assert_eq!(capybara_game::hp_after_hit(20), 0);
    assert_eq!(capybara_game::hp_after_hit(25), 0);
    assert_eq!(capybara_game::hp_after_hit(-3), 20);
}
```

```cargo solution
// file: src/player.rs
pub struct Player {
    hp: i32,
}

impl Player {
    pub fn new() -> Self {
        Self { hp: 20 }
    }

    pub fn hp(&self) -> i32 {
        self.hp
    }

    pub fn take_hit(&mut self, damage: i32) {
        self.hp = (self.hp - damage.max(0)).max(0);
    }
}
```
