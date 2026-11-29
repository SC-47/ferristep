## 讓數值計算器有自己的專案

第 01 課先編譯，再執行。現在把開場和數值計算放進同一個專案，交給 Rust 的專案工具 Cargo 管理。Cargo 會讀設定、找程式入口，再呼叫 Rust 編譯器。

在終端機中，於想存放專案的資料夾執行：

```text
cargo new --bin capybara_game
cd capybara_game
```

`--bin` 建立可以執行的專案。第二行把終端機移到新資料夾。Ferris Step 已替這頁準備好專案，可以直接看檔案和執行。

| 檔案 | 用途 |
| --- | --- |
| `Cargo.toml` | 專案設定。`[package]` 下有名稱、版本和 Rust 語言版次 |
| `src/main.rs` | 程式的入口檔案，執行時從其中的 `main` 開始 |

專案設定所描述的一份程式叫 package。Rust 編譯器一次編譯的程式單位叫 **crate**。這個 package 目前只有一個 crate，從 `src/main.rs` 開始。之後分出更多檔案，也可以同屬一個 crate。

---

## 先檢查，再看開場

在終端機的專案資料夾執行 `cargo check` 可以檢查型別等編譯問題。要建置並執行遊戲，用 `cargo run`。在 Ferris Step 按 **Ctrl+R** 會執行本頁的專案。切換 `Cargo.toml` 和 `src/main.rs`，找出兩處各自使用的名字。

> ⚠️ 直覺陷阱
>
> `cargo check` 成功只表示這次檢查通過。要親眼看到 `println!` 印了什麼，還得執行程式。畫面上的名字由程式決定，和設定中的專案名稱可以不同。

```cargo
// file: Cargo.toml
[package]
name = "capybara_game"
version = "0.1.0"
edition = "2021"
// file: src/main.rs
fn opening() -> String {
    let hp = 15 + 5;
    format!("卡比巴拉的溫泉遠征｜初始血量 {hp}")
}

fn main() {
    println!("{}", opening());
}
```

把第 06 課的公式放在函式裡，就能讓開場呼叫它。若公式回傳的型別寫錯，可以像第 07 課一樣，從診斷的檔名和行號找回問題。

---

## 自己試試

在 `src/lib.rs` 完成 `opening`，讓它用傳來的名字和血量組成「卡比巴拉的溫泉遠征｜初始血量 20」這樣的一行字。保留全形的「｜」和數字前的空格。試著用 `format!` 帶入兩個值。

`src/lib.rs` 是 Cargo 專案可共用的程式入口。這裡把開場函式放進另一個 crate，讓 `src/main.rs` 和測試都能用 `capybara_game::opening` 呼叫。先保留函式前的 `pub`，第 44 課會拆開看。按 **Ctrl+R** 核對不同名稱與血量。

```cargo exercise
// file: Cargo.toml
[package]
name = "capybara_game"
version = "0.1.0"
edition = "2021"
// file: src/main.rs
fn main() {
    println!("{}", capybara_game::opening("卡比巴拉的溫泉遠征", 20));
}
// file: src/lib.rs
pub fn opening(name: &str, hp: u32) -> String {
    todo!()
}
```

```cargo check
// file: tests/opening.rs
use capybara_game::opening;

#[test]
fn shows_title_and_health() {
    assert_eq!(opening("卡比巴拉的溫泉遠征", 20), "卡比巴拉的溫泉遠征｜初始血量 20");
    assert_eq!(opening("橘子小徑", 0), "橘子小徑｜初始血量 0");
}
```

```cargo solution
// file: src/lib.rs
pub fn opening(name: &str, hp: u32) -> String {
    format!("{name}｜初始血量 {hp}")
}
```
