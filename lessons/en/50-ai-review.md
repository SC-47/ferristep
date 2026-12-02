## Write the requirement so it can be verified

Lesson 48 separated a missing save, a damaged file, and a failed read. Now you'll connect those three cases to the game screen. When you ask an AI for a proposal, give it the relevant code, the rules to follow, and examples you can work out by hand. You could write it like this:

> Please wire the existing `load` result into `apply_loaded`. If progress is read, replace the current progress. Only use the new-game settings when the file isn't found. For a damaged file or a failed read, report the original error, keep the current progress, and don't write any file. Change only this function and use the existing types. For example: if the current checkpoint is 4 and a damaged file is read, it should return `Damaged` and the checkpoint should still be 4. Please list the diff and the tests to run.

This lesson gives you a simulated reply you can review right away. In real work, give the AI the signatures of the functions in use and the related tests too, so it answers based on your project.

---

## Read through each branch once

The simulated reply says “load the progress if there is any, and safely start a new game otherwise.” The proposal uses `Ok(Some(progress))` to let the game replace its current progress, then uses `_` to apply the new-game settings to every other result, and always returns `Ok(())` at the end.

| Result of `load` | Requirement | What the proposal does |
| --- | --- | --- |
| `Ok(Some(progress))` | Load it and report success | Matches |
| `Ok(None)` | Start a new game and report success | Matches |
| `Err(Damaged)` | Report the damaged file, keep current progress | Reports success and swaps in a new game |
| `Err(ReadFailed)` | Report the failed read, keep current progress | Reports success and swaps in a new game |

When you meet an unfamiliar call, go back to lesson 45's three questions: what does it take, what does it give back, and when does it fail? Here you can check the signature of this project's `load` and the error notes for `read_to_string` in the standard library. Then walk one damaged file through the whole path and confirm both pieces of data survive: the progress in memory and the save on disk. [`read_to_string` docs](https://doc.rust-lang.org/std/fs/fn.read_to_string.html)

> ⚠️ Intuition trap
>
> An explanation can sound smooth while the code still folds two results into the same branch. If you only test reading back and a missing file, both tests can pass. Only by adding cases for a damaged file and a failed read can you check the keep-the-progress rule.

---

## Project — A game prototype that can save

Use lesson 44's approach to separate gear, character, numbers, and saving. The opening shows the numbers for the Orange Dart and the Hot-Spring Towel Cape, and the save keeps the numbers for the weapon, cape, skill, and checkpoint. Here you use lesson 48's comma format to save and load in the test folder, so you can finish it offline.

1. Open `tests/progress.rs` and read the damaged-file test, then press **Ctrl+R** to reproduce the problem in the AI's proposal.
2. In `src/lib.rs`, fix `apply_loaded` so the three branches each take the path the requirement states. The syntax for changing the current progress is `*current = new_value`, just like the mutable borrow in lesson 10.
3. Press **Ctrl+R** again to check the balance numbers, save-and-load consistency, a damaged file, a failed read, and a failed write. To keep a record in your own project, use the `git diff` from the previous lesson to see the changes, then rerun with `cargo test`. Explain line by line which change matches which rule, then decide whether to adopt it.

To try the opening in a terminal, put a `progress.txt` containing only `1,2,3,4`, with no newline at the end, in your own project, then run `cargo run -- progress.txt`. What comes after `--` is data passed to the game. `std::env::args_os().nth(1)` takes the first item after the program name, which is the save path. Change the `4` in the file to “orange” and run it again, and the opening should report an error and stop. The example's opening only reads the file; only the tests write in the test folder.

```cargo exercise
// file: Cargo.toml
[package]
name = "capybara_game"
version = "0.1.0"
edition = "2021"
// file: src/lib.rs
pub mod balance;
pub mod gear;
pub mod player;
pub mod save;

use save::{LoadError, Progress};

pub fn apply_loaded(
    current: &mut Progress,
    loaded: Result<Option<Progress>, LoadError>,
) -> Result<(), LoadError> {
    match loaded {
        Ok(Some(progress)) => *current = progress,
        _ => *current = Progress { weapon: 1, cape: 2, skill: 3, checkpoint: 0 },
    }
    Ok(())
}
// file: src/main.rs
use capybara_game::{apply_loaded, balance, gear, player::Player, save};
use std::path::Path;

fn main() {
    let mut progress = save::Progress { weapon: 1, cape: 2, skill: 3, checkpoint: 0 };
    if let Some(file) = std::env::args_os().nth(1) {
        let loaded = save::load(Path::new(&file));
        if let Err(error) = apply_loaded(&mut progress, loaded) {
            println!("Couldn't load the save: {error:?}");
            return;
        }
    }

    println!("Starting from checkpoint {}", progress.checkpoint);
    let mut capybara = Player::new();
    let hit = balance::damage(gear::DART_POWER, gear::CAPE_DEFENSE);
    capybara.take_hit(hit);
    println!("Capybara has {} HP left", capybara.hp());
}
// file: src/gear.rs
pub const DART_POWER: i32 = 8; // Weapon: Orange Dart
pub const CAPE_DEFENSE: i32 = 3; // Gear: Hot-Spring Towel Cape
// file: src/balance.rs
pub fn damage(power: i32, defense: i32) -> i32 {
    (power - defense).max(0)
}

pub fn heal(hp: i32, amount: i32, limit: i32) -> i32 {
    (hp + amount).min(limit)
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
// file: tests/balance.rs
use capybara_game::{balance, gear, player::Player};

#[test]
fn damage_has_a_floor_and_healing_has_a_ceiling() {
    assert_eq!(balance::damage(gear::DART_POWER, gear::CAPE_DEFENSE), 5);
    assert_eq!(balance::damage(3, 8), 0);
    assert_eq!(balance::heal(18, 5, 20), 20);

    let mut player = Player::new();
    player.take_hit(25);
    player.take_hit(5);
    assert_eq!(player.hp(), 0);
}
// file: tests/progress.rs
use capybara_game::apply_loaded;
use capybara_game::save::{load, LoadError, Progress};
use std::{env, fs, process};

#[test]
fn preserves_current_progress_and_original_file_on_corruption() {
    let folder = env::temp_dir().join(format!("capybara-review-test-{}", process::id()));
    fs::create_dir(&folder).unwrap();
    let path = folder.join("progress.txt");
    let damaged = "1,2,3,orange";
    fs::write(&path, damaged).unwrap();
    let mut current = Progress { weapon: 4, cape: 5, skill: 6, checkpoint: 4 };
    let result = apply_loaded(&mut current, load(&path));
    let original = fs::read_to_string(&path).unwrap();
    fs::remove_file(&path).unwrap();
    fs::remove_dir(&folder).unwrap();

    assert_eq!(result, Err(LoadError::Damaged));
    assert_eq!(current, Progress { weapon: 4, cape: 5, skill: 6, checkpoint: 4 });
    assert_eq!(original, damaged);
}
// file: src/save.rs
use std::{fs, io, path::Path};

#[derive(Debug, PartialEq)]
pub struct Progress {
    pub weapon: u32,
    pub cape: u32,
    pub skill: u32,
    pub checkpoint: u32,
}

#[derive(Debug, PartialEq)]
pub enum LoadError {
    Damaged,
    ReadFailed,
}

pub fn decode(text: &str) -> Option<Progress> {
    let mut fields = text.split(',');
    let progress = Progress {
        weapon: fields.next()?.parse().ok()?,
        cape: fields.next()?.parse().ok()?,
        skill: fields.next()?.parse().ok()?,
        checkpoint: fields.next()?.parse().ok()?,
    };
    if fields.next().is_some() {
        return None;
    }
    Some(progress)
}

pub fn load(path: &Path) -> Result<Option<Progress>, LoadError> {
    match fs::read_to_string(path) {
        Ok(text) => match decode(&text) {
            Some(progress) => Ok(Some(progress)),
            None => Err(LoadError::Damaged),
        },
        Err(error) if error.kind() == io::ErrorKind::NotFound => Ok(None),
        Err(_) => Err(LoadError::ReadFailed),
    }
}

pub fn save(path: &Path, progress: &Progress) -> io::Result<()> {
    let text = format!("{},{},{},{}", progress.weapon, progress.cape,
                       progress.skill, progress.checkpoint);
    let temp = path.with_extension("tmp");
    fs::write(&temp, text)?;
    fs::rename(&temp, path)
}
```

```cargo check
// file: tests/save.rs
use capybara_game::save::{load, save, LoadError, Progress};
use std::{env, fs, process};

#[test]
fn distinguishes_missing_damaged_and_unreadable() {
    let folder = env::temp_dir().join(format!("capybara-load-test-{}", process::id()));
    fs::create_dir(&folder).unwrap();
    let path = folder.join("progress.txt");

    assert_eq!(load(&path), Ok(None));
    for text in ["1,no,3,4", "1,2,3", "1,2,3,4,5"] {
        fs::write(&path, text).unwrap();
        assert_eq!(load(&path), Err(LoadError::Damaged));
        assert_eq!(fs::read_to_string(&path).unwrap(), text);
    }
    assert_eq!(load(&folder), Err(LoadError::ReadFailed));

    fs::remove_file(&path).unwrap();
    fs::remove_dir(&folder).unwrap();
}

#[test]
fn reads_back_progress_and_preserves_it_on_failed_write() {
    let folder = env::temp_dir().join(format!("capybara-save-test-{}", process::id()));
    fs::create_dir(&folder).unwrap();
    let path = folder.join("progress.txt");
    let old = Progress { weapon: 1, cape: 2, skill: 3, checkpoint: 4 };
    let new = Progress { weapon: 1, cape: 2, skill: 3, checkpoint: 5 };
    save(&path, &old).unwrap();

    let temp = path.with_extension("tmp");
    fs::create_dir(&temp).unwrap();
    assert!(save(&path, &new).is_err());
    assert_eq!(load(&path), Ok(Some(old)));

    fs::remove_dir(&temp).unwrap();
    fs::remove_file(&path).unwrap();
    fs::remove_dir(&folder).unwrap();
}
// file: tests/start_game.rs
use capybara_game::apply_loaded;
use capybara_game::save::{LoadError, Progress};

#[test]
fn loads_progress_or_starts_fresh_only_for_missing_file() {
    let mut current = Progress { weapon: 1, cape: 2, skill: 3, checkpoint: 0 };
    let loaded = Progress { weapon: 7, cape: 8, skill: 9, checkpoint: 5 };
    assert_eq!(apply_loaded(&mut current, Ok(Some(loaded))), Ok(()));
    assert_eq!(current, Progress { weapon: 7, cape: 8, skill: 9, checkpoint: 5 });

    assert_eq!(apply_loaded(&mut current, Err(LoadError::ReadFailed)), Err(LoadError::ReadFailed));
    assert_eq!(current, Progress { weapon: 7, cape: 8, skill: 9, checkpoint: 5 });

    assert_eq!(apply_loaded(&mut current, Ok(None)), Ok(()));
    assert_eq!(current, Progress { weapon: 1, cape: 2, skill: 3, checkpoint: 0 });
}
```

```cargo solution
// file: src/lib.rs
pub mod balance;
pub mod gear;
pub mod player;
pub mod save;

use save::{LoadError, Progress};

pub fn apply_loaded(
    current: &mut Progress,
    loaded: Result<Option<Progress>, LoadError>,
) -> Result<(), LoadError> {
    match loaded {
        Ok(Some(progress)) => *current = progress,
        Ok(None) => *current = Progress { weapon: 1, cape: 2, skill: 3, checkpoint: 0 },
        Err(error) => return Err(error),
    }
    Ok(())
}
```

---

## What you can take with you

Split the work into a few files with clear entry points. Before using someone else's code, check the docs for the version you have. Write the expected result from the requirement, so ordinary cases, edge cases, and errors can all be rerun. When you see a problem, first keep a case that reproduces it, then fix it from the first place it deviates. Record code and tests with the same purpose as one Git commit, and you can trace the change later.

This way of working applies to games, websites, and data analysis. Rust uses Cargo to build projects, get dependencies, and run tests. It uses modules and `pub` to limit where code can be used from, and `Result` to give success and failure their own clear return values.

The next time you get an AI proposal, first say in your own words what each branch does, then challenge it with one counterexample. Like the damaged-file test in this part, keep the case you find. The next time you adjust the code, you can check it against the same rule.
