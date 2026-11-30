## 同一份進度，各系統有自己的家

第 48 課把裝備、技能和復活點寫到 `progress.json`。**目前工作目錄**是程式解讀相對路徑的起點。從別的資料夾啟動遊戲，起點可能跟著變。

把遊戲識別名稱交給 `directories` 的 `ProjectDirs::from`。用 `data_local_dir()` 取得這台機器上的遊戲資料目錄，再接上檔名。

| 系統 | 套件使用的資料位置 |
| --- | --- |
| Linux | `XDG_DATA_HOME`，預設為家目錄下的 `.local/share` |
| macOS | 使用者的 `Library/Application Support` |
| Windows | 使用者的 Local AppData，通常是 `AppData\Local` |

> ⚠️ 直覺陷阱
>
> 直接用 `progress.json`，換個工作目錄就可能讀到另一份。程式旁邊也可能沒有寫入權限。用同一個遊戲識別名稱，就能依目前帳號找到存檔位置。

[directories 6.0.0 的 ProjectDirs 文件](https://docs.rs/directories/6.0.0/directories/struct.ProjectDirs.html#method.data_local_dir)

---

## 先列出存檔位置，再接上存讀

按 **Ctrl+R** 看遊戲選出的路徑。範例只印出位置，不讀寫進度。把這個 Cargo 專案放到自己的資料夾執行 `cargo build`，再從兩個不同的工作目錄用執行檔的完整路徑啟動它。使用同一帳號和資料目錄設定時，兩次印出的路徑應相同。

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
        Some(path) => println!("卡比巴拉存檔位置：{}", path.display()),
        None => println!("找不到遊戲資料目錄，無法自動存檔。"),
    }
}
```

`PathBuf` 是可以擁有、組合的路徑資料。`display()` 讓路徑能顯示在畫面上。函式回傳 `Option`，遇到 `None` 時，`?` 會提早回傳 `None`。

接回遊戲時，先用 `std::fs::create_dir_all` 建立遊戲資料目錄和缺少的上層資料夾。成功後才照第 48 課在同一目錄寫暫存檔，再替換正式檔。若找不到目錄，或建立目錄、寫入或替換失敗，顯示存檔失敗，保留原檔和遊戲裡尚未存下的進度，讓玩家可以重試。讀檔時，只有確定存檔不存在才當成新局。解析失敗或讀不到內容就提示玩家。

從第 48 課改用 Windows 的本機資料目錄時，原先用 `data_dir()` 寫下的檔案可能在另一個位置。如果已經有測試玩家，先保留原檔，再做一次明確的搬移並驗證讀得到。完成後在各平台存一次進度，換工作目錄啟動遊戲，確認讀回同一件裝備、技能和旗子。

---

## 自己試試

測試會把三個平台已查好的遊戲資料目錄填進 `DataDirs`，就像把 `directories` 的結果當作參數交給程式。用 `choose_save_path` 選出對應欄位，存在時接上 `progress.json`，缺少該欄位時回傳 `None`。

用 `may_replace` 判斷能不能進入替換正式檔的步驟。只有資料目錄存在、建立目錄成功而且暫存檔寫好，才回傳 `true`。練習只做判斷，按 **Ctrl+R** 就能用固定資料檢查。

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
