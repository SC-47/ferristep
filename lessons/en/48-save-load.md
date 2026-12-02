## Record the gear, skill, and checkpoint

When you close the game, the character data in memory disappears. To save, turn lesson 20's loadout into text and write it to a file. This time you'll remember the weapon (Orange Dart), the equipped cape (Hot-Spring Towel Cape), the skill (Magnet Pull), and the checkpoint by number. When reading back, the game's own lists tell you what each number means.

Lesson 45's `serde_json` can turn these fields into JSON. `std::fs` handles file operations. `write` writes text and `read_to_string` reads it back, and both can fail. First, look at one complete write and read-back.

---

## Write a new file first, then replace the old one

Treat `progress.json` as the real file. First write the new data to `progress.tmp` in the same folder, and only call `rename` to replace the real file once that succeeds. If writing the temporary file fails, the original real file is still there. The example uses a freshly made test folder and only shows a single program writing a file. `join` attaches a file name to the end of a folder path.

`#[derive(PartialEq, Debug)]` lets `assert_eq!` compare the whole struct and show its contents when they differ. This page uses `unwrap()` so the example stops on any failure. A real game should hand the error back to the caller. Press **Ctrl+R** to see the four fields read back; the first run may need the network. [`rename` in the standard library](https://doc.rust-lang.org/std/fs/fn.rename.html)

```cargo
// file: Cargo.toml
[package]
name = "capybara_game"
version = "0.1.0"
edition = "2021"

[dependencies]
serde = { version = "1", features = ["derive"] }
serde_json = "1"
// file: src/main.rs
use serde::{Deserialize, Serialize};
use std::{env, fs, process};

#[derive(Debug, PartialEq, Serialize, Deserialize)]
struct Progress {
    weapon: u32,
    cape: u32,
    skill: u32,
    checkpoint: u32,
}

fn main() {
    let folder = env::temp_dir().join(format!("capybara-json-{}", process::id()));
    fs::create_dir(&folder).unwrap();
    let temp = folder.join("progress.tmp");
    let path = folder.join("progress.json");

    let before = Progress { weapon: 1, cape: 2, skill: 3, checkpoint: 4 };
    let text = serde_json::to_string(&before).unwrap();
    fs::write(&temp, text).unwrap();
    fs::rename(&temp, &path).unwrap();

    let text = fs::read_to_string(&path).unwrap();
    let after: Progress = serde_json::from_str(&text).unwrap();
    assert_eq!(after, before);
    println!("{text}");

    fs::remove_file(&path).unwrap();
    fs::remove_dir(&folder).unwrap();
}
```

`env::temp_dir()` finds the system's temporary location. `process::id()` is the number of this run, used to build the folder name. `create_dir` fails if a folder with that name already exists, so the example only touches the folder it just made, and at the end deletes the file it created and the empty folder.

---

## Find each system's save location

A real game should keep progress in the user-data folder each system designates. Use `ProjectDirs::from` from `directories`, passing a domain prefix, an organization name, and the game name, to get the matching location. If there's no usable location, it returns `None`. `data_dir()` hands back a path, and the example only prints the location. When the game actually writes, it still has to create the folder. [`ProjectDirs` docs](https://docs.rs/directories/6.0.0/directories/struct.ProjectDirs.html)

```cargo
// file: Cargo.toml
[package]
name = "capybara_game"
version = "0.1.0"
edition = "2021"

[dependencies]
directories = "6"
// file: src/main.rs
use directories::ProjectDirs;

fn main() {
    match ProjectDirs::from("com", "Orange Springs", "Capybara Game") {
        Some(dirs) => {
            let path = dirs.data_dir().join("progress.json");
            println!("{}", path.display());
        }
        None => println!("Couldn't find the game data folder"),
    }
}
```

---

## First play, a damaged file, and a failed read

First separate the read results clearly. Only start a new game when the read reports that the file wasn't found. This lesson's tests create the folder ahead of time, so “not found” means the save is missing from it.

| Result of reading or parsing | What should the game do? |
| --- | --- |
| Save not found | Start a new game |
| Text was read, but the field format is wrong | Report it as damaged and keep the original file |
| The text couldn't even be read, for example no permission | Report that the read failed and keep the original file |
| All four fields read successfully | Continue the earlier game |

> ⚠️ Intuition trap
>
> Seeing a file only tells you that it's there. If you write default values the moment you hit an error, progress that could still have been rescued gets overwritten.

---

## Try it yourself

The offline version writes the weapon, cape, skill, and checkpoint numbers in order as `1,2,3,4`. A space after a comma, a missing field, an extra field, and a non-number all count as format errors. `split(',')` cuts out the fields one by one, `next()` takes the next one, and `.ok()` turns `Ok` into `Some` and `Err` into `None`. Here, `?` on an `Option` returns early when it meets `None`.

Finish `load` in `save.rs`. Read `path` with `fs::read_to_string`. Text in the right format maps to `Ok(Some(progress))`, or to `Err(LoadError::Damaged)` when it's wrong. In this example, `NotFound` maps to `Ok(None)`, and every other read failure, including text that can't be decoded, maps to `Err(LoadError::ReadFailed)`. `error.kind()` returns the error's category. Press **Ctrl+R** to check the three failure cases and that saving then loading gives back the same data.

```cargo exercise
// file: Cargo.toml
[package]
name = "capybara_game"
version = "0.1.0"
edition = "2021"
// file: src/lib.rs
pub mod save;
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
    todo!()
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
```

```cargo solution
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

`with_extension("tmp")` swaps the last extension of the file name and stays in the same folder. The test deliberately creates a folder at that spot so the write fails, then reads the real file to confirm the old progress is still there.
