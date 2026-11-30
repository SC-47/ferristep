## 打包之前，數一數要交出的檔案

在目標系統執行 `cargo build --release`，Cargo 會把發佈用的執行檔放進 `target/release/`。**發佈檔**是給玩家下載的成品，通常還會帶著遊戲使用的圖片、地圖和授權。檢查時先把它們集中到一個乾淨的資料夾。

「卡比巴拉溫泉道」這次要帶執行檔、`assets/hero.png`、`assets/hot-spring.map`、`licenses/OFL.txt` 和 `README.txt`。第 71 課的字型已經放進執行檔，仍要交付原版權和授權文字。如果改成執行時讀字型檔，就也要把字型檔本身列入清單。你自己的存檔留在第 70 課選出的資料目錄。

> ⚠️ 直覺陷阱
>
> 在開發資料夾能啟動，可能是程式剛好讀到了留在那裡的圖片或關卡。把發佈檔解開到空資料夾，從另一個工作目錄啟動，才容易找出漏包的檔案和相對路徑問題。

---

## 同一個遊戲有三種交付方式

**簽章**讓系統檢查檔案由哪個發佈者簽署，以及簽署後內容有沒有被改。**公證**是 macOS 發佈流程的一環，由 Apple 接收已簽章的成品並執行檢查。壓縮只是把檔案收進一個包裡。

| 系統 | 正式成品的準備 |
| --- | --- |
| Linux | 可以先備好 AppDir（裝著程式、資源、啟動入口的目錄），再用 `appimagetool` 產生 AppImage。也可選 Flatpak，宣告遊戲需要的執行環境與權限，並從 Flatpak 套件庫輸出單檔測試包。 |
| macOS | 把執行檔及資源整理進 `.app`。在 Mac App Store 之外正式發佈時，準備 Apple 的 Developer ID Application 憑證，用 `codesign` 簽章，再用 `notarytool` 提交公證。收到通過結果後，照 Apple 的流程準備交付下載。 |
| Windows | 把 `.exe` 和資源整理成可解壓縮的資料夾，或再做成安裝程式。正式簽署需要 Windows 信任的程式碼簽章憑證。用 Windows SDK 的 `signtool` 簽署並驗證要交付的執行檔或安裝程式。 |

[AppImage 工具](https://docs.appimage.org/introduction/software-overview.html) · [Flatpak 單檔包](https://docs.flatpak.org/en/latest/single-file-bundles.html) · [Apple 簽章與公證](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution) · [Microsoft SignTool](https://learn.microsoft.com/en-us/windows/win32/seccrypto/signtool)

---

## 在乾淨的系統驗收

選一台符合目標系統和**處理器架構**的機器。架構是處理器使用的指令種類，例如 x86_64 或 arm64。把系統、架構和遊戲版本放進檔名，像 `hot-spring-0.1.0-linux-x86_64.AppImage`。打包工具和系統需要的資料夾結構各有差異，表中的做法從對應平台的發佈版執行檔開始。

沒有憑證時，先做內部測試用的壓縮包，在允許測試程式的環境確認基本功能。作業系統若攔住啟動，就把攔阻訊息和平台記入結果。簽章或公證完成後，再用正式包重新驗收。測試環境可以是一台沒裝 Rust 的電腦，或一個乾淨的虛擬機，也就是在電腦裡執行的另一套作業系統。

1. 解開或安裝成品，啟動遊戲，確認卡比巴拉、地圖和繁體中文都可讀。
2. 啟用右旗並存檔。關閉後再開一次，確認進度還在。
3. 記錄作業系統、架構、遊戲版本和下載的檔名。Flatpak 試包也要確認所需的執行環境可取得。

---

## 讓測試者從檔名挑到自己的版本

內部測試用的壓縮包也寫上版本、系統和架構。把這三段交給 `format!`，換一個目標時就只要換資料。按 **Ctrl+R** 比較兩份成品。

```rust
fn main() {
    let version = "0.1.0";
    let targets = [("macos", "arm64"), ("windows", "x86_64")];
    for (system, arch) in targets {
        let file = format!("hot-spring-{version}-{system}-{arch}.tar.gz");
        println!("{file}");
    }
}
```

---

## 自己試試

在這個練習中，`test_archive` 要回傳內部測試壓縮包的檔名，格式是 `hot-spring-版本-系統-架構.tar.gz`。三個系統標記是 `linux`、`macos`、`windows`。架構和版本由測試直接給定。

`missing_files` 檢查壓縮前的資料夾清單，先查該平台的執行檔（Windows 用 `capybara_game.exe`，其他用 `capybara_game`），再依序查 `assets/hero.png`、`assets/hot-spring.map`、`licenses/OFL.txt`、`README.txt`。回傳缺少的項目，順序照檢查順序。按 **Ctrl+R** 檢查。

```exercise
#[derive(Clone, Copy)]
enum Target { Linux, Mac, Windows }

fn test_archive(target: Target, version: &str, arch: &str) -> String {
    todo!()
}

fn missing_files(target: Target, files: &[&str]) -> Vec<&'static str> {
    todo!()
}
```

```check
fn main() {
    use Target::*;
    assert_eq!(test_archive(Linux, "0.1.0", "x86_64"), "hot-spring-0.1.0-linux-x86_64.tar.gz");
    assert_eq!(test_archive(Mac, "0.2.0", "arm64"), "hot-spring-0.2.0-macos-arm64.tar.gz");
    assert_eq!(test_archive(Windows, "0.1.0", "x86_64"), "hot-spring-0.1.0-windows-x86_64.tar.gz");
    let complete = ["README.txt", "capybara_game", "assets/hero.png",
                    "assets/hot-spring.map", "licenses/OFL.txt"];
    assert!(missing_files(Linux, &complete).is_empty());
    assert!(missing_files(Mac, &complete).is_empty());
    assert_eq!(missing_files(Windows, &complete), vec!["capybara_game.exe"]);
    assert_eq!(missing_files(Windows, &["capybara_game.exe", "README.txt"]),
               vec!["assets/hero.png", "assets/hot-spring.map", "licenses/OFL.txt"]);
    assert_eq!(missing_files(Mac, &complete[1..]), vec!["README.txt"]);
}
```

```solution
#[derive(Clone, Copy)]
enum Target { Linux, Mac, Windows }

fn test_archive(target: Target, version: &str, arch: &str) -> String {
    let os = match target {
        Target::Linux => "linux",
        Target::Mac => "macos",
        Target::Windows => "windows",
    };
    format!("hot-spring-{version}-{os}-{arch}.tar.gz")
}

fn missing_files(target: Target, files: &[&str]) -> Vec<&'static str> {
    let program = match target {
        Target::Windows => "capybara_game.exe",
        _ => "capybara_game",
    };
    [program, "assets/hero.png", "assets/hot-spring.map", "licenses/OFL.txt", "README.txt"]
        .into_iter()
        .filter(|path| !files.contains(path))
        .collect()
}
```
