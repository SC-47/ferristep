## One save file, a proper home on every system

Lesson 48 wrote gear, skills, and the revive point to `progress.json`. The **current working directory** is the starting point the program uses to resolve relative paths. If the game is launched from a different folder, that starting point can change.

Give the `directories` crate's `ProjectDirs::from` your game's identifiers. Then call `data_local_dir()` to get this machine's game data folder, and add the file name on the end.

| System | Where the crate puts game data |
| --- | --- |
| Linux | `XDG_DATA_HOME`, which defaults to `.local/share` in the home folder |
| macOS | The user's `Library/Application Support` |
| Windows | The user's Local AppData, usually `AppData\Local` |

> ⚠️ Intuition trap
>
> If you just use `progress.json`, a different working directory can pick up a different file. The folder next to the program might not be writable either. With the same game identifiers, the program finds the right save location for whoever is logged in.

[directories 6.0.0 docs for ProjectDirs](https://docs.rs/directories/6.0.0/directories/struct.ProjectDirs.html#method.data_local_dir)

---

## List the save location first, then read and write

Press **Ctrl+R** to see the path the game picks. The example only prints the location and doesn't read or write progress. Put this Cargo project in a folder of your own and run `cargo build`. Then launch the built program from two different working directories, using its full path. With the same account and data folder settings, both runs should print the same path.

```cargo
// file: Cargo.toml
[package]
name = "capybara_save_path"
version = "0.1.0"
edition = "2021"

[dependencies]
directories = "=6.0.0"
// file: src/main.rs
use directories::ProjectDirs;
use std::path::PathBuf;

fn save_path() -> Option<PathBuf> {
    let dirs = ProjectDirs::from("com", "Orange Springs", "Capybara Game")?;
    Some(dirs.data_local_dir().join("progress.json"))
}

fn main() {
    match save_path() {
        Some(path) => println!("Capybara's save file: {}", path.display()),
        None => println!("Could not find a game data folder, so autosave is off."),
    }
}
```

`PathBuf` is a path value you can own and build up. `display()` lets a path be shown on screen. The function returns an `Option`, so when something is `None`, the `?` returns `None` early.

When you plug this back into the game, first call `std::fs::create_dir_all` to create the game data folder and any missing parent folders. Only after that succeeds, follow lesson 48: write a temporary file in the same folder, then swap it in for the real file. If the folder can't be found, or creating it, writing, or swapping fails, show a save-failed message. Keep the old file and the progress that hasn't been saved yet, so the player can try again. When loading, only treat the save as a new game if you're sure the file doesn't exist. If it can't be parsed or read, tell the player.

If you switch from lesson 48's `data_dir()` to Windows' local data folder, files written earlier may be in a different place. If you already have playtesters, keep their old files, do one clear move, and check that the files can be read. Then save once on each platform, launch the game from another working directory, and confirm it reads back the same gear, skills, and flags.

---

## Try it yourself

The test fills `DataDirs` with already-looked-up game data folders for three platforms, as if you had passed the `directories` results in as arguments. Use `choose_save_path` to pick the matching field. If it's there, add `progress.json`. If that field is missing, return `None`.

Use `may_replace` to decide whether it's safe to swap in the real file. Return `true` only if the data folder exists, creating the folder succeeded, and the temporary file is written. The exercise only makes the decision, so **Ctrl+R** checks it with fixed data.

```exercise
use std::path::{Path, PathBuf};

enum System { Linux, Mac, Windows }

struct DataDirs<'a> {
    linux: Option<&'a Path>,
    mac: Option<&'a Path>,
    windows: Option<&'a Path>,
}

fn choose_save_path(system: System, dirs: &DataDirs<'_>) -> Option<PathBuf> {
    todo!()
}

fn may_replace(path: Option<&Path>, directory_ready: bool, temp_written: bool) -> bool {
    todo!()
}
```

```check
fn main() {
    let dirs = DataDirs {
        linux: Some(Path::new("/sample/linux-game")),
        mac: Some(Path::new("/sample/Application Support/game")),
        windows: Some(Path::new("test-user/Local/game/data")),
    };
    assert_eq!(choose_save_path(System::Linux, &dirs), Some(PathBuf::from("/sample/linux-game/progress.json")));
    assert_eq!(choose_save_path(System::Mac, &dirs), Some(PathBuf::from("/sample/Application Support/game/progress.json")));
    assert_eq!(choose_save_path(System::Windows, &dirs), Some(PathBuf::from("test-user/Local/game/data/progress.json")));

    let missing = DataDirs { windows: None, ..dirs };
    assert_eq!(choose_save_path(System::Windows, &missing), None);
    let path = choose_save_path(System::Linux, &missing);
    assert!(may_replace(path.as_deref(), true, true));
    assert!(!may_replace(path.as_deref(), false, true));
    assert!(!may_replace(path.as_deref(), true, false));
    assert!(!may_replace(None, true, true));
}
```

```solution
use std::path::{Path, PathBuf};

enum System { Linux, Mac, Windows }

struct DataDirs<'a> {
    linux: Option<&'a Path>,
    mac: Option<&'a Path>,
    windows: Option<&'a Path>,
}

fn choose_save_path(system: System, dirs: &DataDirs<'_>) -> Option<PathBuf> {
    let base = match system {
        System::Linux => dirs.linux,
        System::Mac => dirs.mac,
        System::Windows => dirs.windows,
    }?;
    Some(base.join("progress.json"))
}

fn may_replace(path: Option<&Path>, directory_ready: bool, temp_written: bool) -> bool {
    path.is_some() && directory_ready && temp_written
}
```
