## 把裝備、技能和重生點記下來

關掉遊戲後，記憶體裡的角色資料就不在了。存檔要把第 20 課的角色配置轉成文字再寫進檔案。這次用編號記住武器橘之鏢、裝備溫泉毛巾披風、技能磁力和重生點。讀回時再用遊戲的清單查編號代表什麼。

第 45 課的 `serde_json` 可以把這些欄位轉成 JSON。`std::fs` 則提供檔案操作。`write` 寫入文字，`read_to_string` 讀回文字，兩者都可能失敗。先看一次完整的寫入與讀回。

---

## 先寫新檔，成功後才替換舊檔

把 `progress.json` 當作正式檔。先把新資料寫進同一個資料夾的 `progress.tmp`，成功後才呼叫 `rename` 替換正式檔。若寫暫存檔時失敗，原本的正式檔還在。範例使用一個新建的測試資料夾，只示範單一程式寫檔。`join` 把檔名接到資料夾路徑後面。

`#[derive(PartialEq, Debug)]` 讓 `assert_eq!` 能比較整份結構，並在不相等時顯示內容。本頁用 `unwrap()` 讓範例在任何失敗時停下來；實際遊戲要把錯誤交回呼叫者。按 **Ctrl+R** 看讀回的四個欄位，第一次可能需要網路。 [標準函式庫的 `rename`](https://doc.rust-lang.org/std/fs/fn.rename.html)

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

`env::temp_dir()` 找到系統的測試用暫存位置。`process::id()` 是這次執行的編號，用來組出資料夾名稱。`create_dir` 遇到同名資料夾會失敗，所以範例只在自己新建的資料夾動手，最後刪掉剛建立的檔案與空資料夾。

---

## 找到各系統的存檔位置

正式遊戲應在各系統指定的使用者資料目錄下存放進度。用 `directories` 的 `ProjectDirs::from` 傳入網域開頭、組織名和遊戲名，取出對應位置。找不到可以用的位置時回傳 `None`。`data_dir()` 交回路徑，範例只顯示位置；遊戲要寫入時還得建立資料夾。 [`ProjectDirs` 文件](https://docs.rs/directories/6.0.0/directories/struct.ProjectDirs.html)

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
        None => println!("找不到遊戲資料目錄"),
    }
}
```

---

## 第一次遊玩、壞檔和讀取失敗

先把讀檔結果分清楚。只在讀取回報找不到檔案時，讓玩家開始新局。本課的測試會事先建立資料夾，因此「找不到」指其中缺少存檔。

| 讀取或解析的結果 | 遊戲應該怎麼做？ |
| --- | --- |
| 找不到存檔 | 開新局 |
| 讀到文字，但欄位格式不對 | 顯示損壞，保留原檔 |
| 連文字都讀不了，例如沒有權限 | 顯示讀取失敗，保留原檔 |
| 四個欄位都讀成功 | 繼續先前的遊戲 |

> ⚠️ 直覺陷阱
>
> 看得到檔案，只能確定它在那裡。若一遇到錯誤就寫入預設值，原本還可能救回來的進度會被覆蓋。

---

## 自己試試

離線版本把武器、披風、技能、重生點編號依序寫成 `1,2,3,4`。逗號後的空白、缺欄、多欄和非數字都視為格式錯誤。`split(',')` 逐一切出欄位，`next()` 取下一個，`.ok()` 把 `Ok` 轉成 `Some`、把 `Err` 轉成 `None`。這裡用 `Option` 的 `?` 遇到 `None` 就提早交回。

在 `save.rs` 完成 `load`。用 `fs::read_to_string` 讀 `path`。文字格式對應到 `Ok(Some(進度))` 或 `Err(LoadError::Damaged)`。這個範例將 `NotFound` 對應到 `Ok(None)`，其他讀取失敗，包括無法解成文字，都對應到 `Err(LoadError::ReadFailed)`。`error.kind()` 會交回錯誤分類。按 **Ctrl+R** 檢查三種失敗情形以及存讀一致。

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

`with_extension("tmp")` 換掉檔名最後的副檔名，保留同一資料夾。測試故意在該位置建立一個資料夾，讓寫入失敗，再讀正式檔確認舊進度還在。
