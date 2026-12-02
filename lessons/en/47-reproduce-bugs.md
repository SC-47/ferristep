## Shrink the run that went wrong

A tester reports that Capybara fell at the spring's edge, and when it revived, its HP was wrong. First write down the starting HP, the order of events, what you expected, and what you actually saw. If you can follow the same steps and see the bug again, you have **reproduced** it.

Remove events one by one, such as walking, swapping capes, and waiting for an animation, and rerun after each removal. This time, all it takes is starting at 5 HP and then getting hurt twice, and the bug appears before the revive. That shortest sequence of events you keep is your reproduction case.

---

## Find the first deviation

The rule is that HP never goes below 0 after being hurt. At 0 HP the character has already fallen, so later damage doesn't change HP. Use lesson 07's method: temporarily print HP after every update, and check row by row from the first step.

| Step | Expected HP | Buggy version |
| --- | --- | --- |
| Start | 5 | 5 |
| Takes 5 damage | 0 | 0 |
| Takes 2 more damage after falling | 0 | -2 |

On the second hit, the program still subtracted HP. Try an even shorter edge case: if the first hit does 6 damage, HP drops to -1 in a single step. Both cases point to the same update rule.

> ⚠️ Intuition trap
>
> “HP looks weird when reviving” describes the moment you noticed the problem. Trace back to the first deviation, and you'll know to check the HP subtraction first. Deleting the failing test just means one less rule gets checked.

---

## Try it yourself

`Player` keeps its HP private. First read `tests/repro.rs`, then press **Ctrl+R** to reproduce the two-hit problem. Fix `take_hit`: damage is a small non-negative integer, and the HP floor is 0. Then confirm that the player can be hurt again after reviving. Keep the reproduction test, so it can still check things when you change numbers later.

`pub mod player;` lets other crates, such as tests, find the character through `capybara_game::player::Player`. Normal game flow and the reproduction test both go through the same method.

```cargo exercise
// file: Cargo.toml
[package]
name = "capybara_game"
version = "0.1.0"
edition = "2021"
// file: src/lib.rs
pub mod player;
// file: src/player.rs
pub struct Player {
    hp: i32,
}

impl Player {
    pub fn new() -> Self {
        Self { hp: 5 }
    }

    pub fn hp(&self) -> i32 {
        self.hp
    }

    pub fn take_hit(&mut self, damage: i32) {
        self.hp -= damage;
    }

    pub fn revive(&mut self) {
        if self.hp == 0 {
            self.hp = 5;
        }
    }
}
// file: tests/repro.rs
use capybara_game::player::Player;

#[test]
fn a_second_hit_cannot_reduce_health_below_zero() {
    let mut player = Player::new();
    player.take_hit(5);
    assert_eq!(player.hp(), 0);
    player.take_hit(2);
    assert_eq!(player.hp(), 0);
}
```

```cargo check
// file: tests/revival.rs
use capybara_game::player::Player;

#[test]
fn can_fight_again_after_revival() {
    let mut player = Player::new();
    player.take_hit(6);
    assert_eq!(player.hp(), 0);
    player.revive();
    assert_eq!(player.hp(), 5);
    player.take_hit(1);
    assert_eq!(player.hp(), 4);
}

#[test]
fn living_player_does_not_refill_by_reviving() {
    let mut player = Player::new();
    player.take_hit(2);
    player.revive();
    assert_eq!(player.hp(), 3);
}
```

```cargo solution
// file: src/player.rs
pub struct Player {
    hp: i32,
}

impl Player {
    pub fn new() -> Self {
        Self { hp: 5 }
    }

    pub fn hp(&self) -> i32 {
        self.hp
    }

    pub fn take_hit(&mut self, damage: i32) {
        self.hp = (self.hp - damage).max(0);
    }

    pub fn revive(&mut self) {
        if self.hp == 0 {
            self.hp = 5;
        }
    }
}
```
