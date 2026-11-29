## 把需求寫到可以驗證

第 48 課分清了缺少存檔、讀到壞檔和讀取失敗。現在要把這三種情形接到遊戲畫面。請 AI 提案時，交給它一段相關程式、要遵守的規則和能手算的例子。可以這樣寫：

> 請在 `apply_loaded` 接上既有的 `load` 結果。讀到進度就換掉目前進度，找不到檔案才使用新局設定。壞檔或讀取失敗時回報原錯誤，保留目前進度，也不要寫檔。只改這個函式，使用現有型別。舉例：目前重生點是 4，讀到壞檔時應回傳 `Damaged`，重生點仍是 4。請列出差異和要跑的測試。

本課提供一份模擬回覆，可以直接審查。實際合作時，把目前用到的函式簽名和有關的測試一起給 AI，讓它依手邊的專案回答。

---

## 順著每個分支讀一次

模擬回覆說「有進度就載入，其他情形就安全地開新局」。提案用 `Ok(Some(progress))` 讓遊戲換掉目前進度，接著用 `_` 將其餘結果都套上新局設定，最後一律回傳 `Ok(())`。

| `load` 的結果 | 需求 | 提案的結果 |
| --- | --- | --- |
| `Ok(Some(進度))` | 載入並回報成功 | 相符 |
| `Ok(None)` | 開新局並回報成功 | 相符 |
| `Err(Damaged)` | 回報壞檔，保留目前進度 | 回報成功並換成新局 |
| `Err(ReadFailed)` | 回報讀取失敗，保留目前進度 | 回報成功並換成新局 |

碰到陌生的呼叫，就回到第 45 課的三個問題：吃什麼、給回什麼、何時失敗。這裡可核對本專案 `load` 的簽名，以及標準函式庫中 `read_to_string` 的錯誤說明。接著用一個壞檔走完整條路，確認兩份資料都還在：記憶體裡的進度和磁碟上的存檔。 [`read_to_string` 文件](https://doc.rust-lang.org/std/fs/fn.read_to_string.html)

> ⚠️ 直覺陷阱
>
> 說明看起來通順，程式仍可能把兩種結果接成同一個分支。只測能讀回和缺檔，兩條測試都可能通過。加上壞檔與讀取失敗的案例，才能核對保留進度的規則。

---

## 專案｜可存檔的遊戲雛形

用第 44 課的方式分開裝備、角色、數值和存檔。開場展示橘之鏢與溫泉毛巾披風的數值，存檔保留武器、披風、技能與重生點的編號。此處以第 48 課的逗號格式在測試資料夾存讀，可離線完成。

1. 打開 `tests/progress.rs` 讀壞檔測試，再按 **Ctrl+R** 重現 AI 提案的問題。
2. 在 `src/lib.rs` 修正 `apply_loaded`，讓三種分支各走需求規定的路。修改目前進度的語法是 `*current = 新值`，和第 10 課的修改借用一樣。
3. 再按 **Ctrl+R**，核對數值平衡、存讀一致、壞檔、讀取失敗和寫入失敗。想在自己的專案留紀錄，可用上課的 `git diff` 查修改，再用 `cargo test` 重跑。逐行說明哪些修改對應哪條規則，再決定是否採用。

想在終端機試開場，可以在自己的專案放一個只有 `1,2,3,4`、結尾沒有換行的 `progress.txt`，再執行 `cargo run -- progress.txt`。`--` 後面是交給遊戲的資料。`std::env::args_os().nth(1)` 取執行名稱後的第一項，也就是存檔路徑。把檔案的 `4` 改成「橘子」再跑，開場應回報錯誤並停下。範例的開場只讀檔，測試才會在測試目錄寫入。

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
            println!("讀檔失敗：{error:?}");
            return;
        }
    }

    println!("從重生點 {} 出發", progress.checkpoint);
    let mut capybara = Player::new();
    let hit = balance::damage(gear::DART_POWER, gear::CAPE_DEFENSE);
    capybara.take_hit(hit);
    println!("卡比巴拉剩 {} 點血量", capybara.hp());
}
// file: src/gear.rs
pub const DART_POWER: i32 = 8; // 武器：橘之鏢
pub const CAPE_DEFENSE: i32 = 3; // 裝備：溫泉毛巾披風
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
    let damaged = "1,2,3,橘子";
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

## 帶得走的觀念

把工作分給幾個有清楚入口的檔案。使用別人的程式前，查目前版本的文件。從需求寫出預期，讓普通情況、邊界和錯誤都能重跑。看到問題時，先留下能重現的案例，再從第一個偏離的地方修。把有同一目的的程式和測試記成一次 Git 提交，日後就能查回改動。

這套做法可以用在遊戲、網站和資料分析。Rust 用 Cargo 建置專案、取得相依套件並執行測試，用模組和 `pub` 限制可以從哪裡使用程式，也能用 `Result` 讓成功與失敗各自有明確的回傳值。

下次收到一份 AI 提案，先用自己的話說出各分支做什麼，再用一個反例挑戰它。像本部的壞檔測試一樣，把找到的案例留下來。下次再調整程式，就能用同一條規則核對。
