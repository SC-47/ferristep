## 先讀參數、回傳值和失敗條件

卡比巴拉輸入等級時，遊戲收到的是文字。第 16 課用 `parse` 把文字讀成數字。打開標準函式庫的文件，從 `str::parse` 的範例找呼叫方式，再沿著 `u32` 的文字轉換說明找輸入限制。 [`str::parse`](https://doc.rust-lang.org/std/primitive.str.html#method.parse) · [`u32` 的文字轉換](https://doc.rust-lang.org/std/primitive.u32.html#impl-FromStr-for-u32)

| 要確認的事 | 在本課的答案 |
| --- | --- |
| 從哪個值呼叫？ | 從要讀取的字串呼叫 `text.parse()` |
| 怎麼指定讀成什麼？ | 用 `text.parse::<u32>()`，或從回傳型別讓 Rust 推出 `u32` |
| 回傳什麼？ | `Result`，成功時有數字，失敗時有 `ParseIntError` |
| 哪些輸入會失敗？ | 例如夾有空白、帶有錯字，或超出 `u32` 能存的上限 |

`"12"` 能讀成 12，`" 12 "` 會失敗。若遊戲規則決定接受前後空白，就先用 `trim()` 取得去掉前後空白的字串切片，再交給 `parse()`。

---

## 找得到功能，也要對得上版本

將角色資料轉成可保存的文字時，可以用他人已打包好的程式。需要用到的套件叫**相依套件**，列在 `Cargo.toml` 的 `[dependencies]`。先寫下需求，再讀套件的功能、範例和錯誤說明。

| 這次的需求 | 選用 |
| --- | --- |
| 告訴 Rust 哪些結構可轉換 | `serde` 加上 `derive` 功能 |
| 用文字記錄欄位的名字和值 | `serde_json`，輸出格式叫 JSON |
| 把這份文字讀回原來的結構 | `serde_json::from_str`，確認指定的型別和輸入格式 |

選套件時也看它支援的 Rust 版本、授權條款，以及近期是否有人維護。Cargo 按設定挑出可用版本，將實際挑到的版本記在 `Cargo.lock`。例如設定 `"1"` 會接受相容的 1.x 版本。 [Cargo 的套件版本規則](https://doc.rust-lang.org/cargo/reference/specifying-dependencies.html)

> ⚠️ 直覺陷阱
>
> 文件裡出現函式名稱，不保證目前裝的版本已有這個函式。先對照 `Cargo.lock`，在 docs.rs 切換到對應版本；範例需要開啟的功能也要在設定檔裡打開。

---

## 把角色資料轉成文字再讀回

`#[derive(...)]` 請 Rust 為結構產生括號裡指定的功能。這裡先使用現成寫法，`Serialize` 讓欄位可轉出，`Deserialize` 讓欄位可讀回。設定裡的 `features = ["derive"]` 開啟這項功能。

`to_string` 借看角色資料並回傳 `Result`。`from_str` 借看 JSON 文字，這裡從 `restored: Profile` 知道要讀回哪一種結構。缺少必要的欄位或將數字寫成字串，都會得到錯誤。範例的輸入由程式自己準備，所以用 `unwrap()` 要求成功，再核對欄位。第一次執行可能需要網路下載套件。 [`to_string`](https://docs.rs/serde_json/1/serde_json/fn.to_string.html) · [`from_str`](https://docs.rs/serde_json/1/serde_json/fn.from_str.html)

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

#[derive(Serialize, Deserialize)]
struct Profile {
    name: String,
    level: u32,
}

fn main() {
    let capybara = Profile { name: String::from("卡比巴拉"), level: 2 };
    let text = serde_json::to_string(&capybara).unwrap();
    println!("{text}");

    let restored: Profile = serde_json::from_str(&text).unwrap();
    assert_eq!(restored.name, capybara.name);
    assert_eq!(restored.level, capybara.level);
}
```

---

## 自己試試

等級欄位允許前後空白。完成 `read_level`，去掉前後空白後用 `parse` 讀成 `u32`。保留失敗結果，不用猜預設等級。`std::num::ParseIntError` 是文件給的整數轉換錯誤型別。按 **Ctrl+R** 核對，本頁只用標準函式庫。

```cargo exercise
// file: Cargo.toml
[package]
name = "capybara_game"
version = "0.1.0"
edition = "2021"
// file: src/lib.rs
use std::num::ParseIntError;

pub fn read_level(text: &str) -> Result<u32, ParseIntError> {
    todo!()
}
```

```cargo check
// file: tests/level.rs
use capybara_game::read_level;

#[test]
fn reads_integer_with_optional_spacing() {
    assert_eq!(read_level("3"), Ok(3));
    assert_eq!(read_level("  12\n"), Ok(12));
}

#[test]
fn reports_invalid_numbers() {
    for text in ["橘子", "1 2", "", "-1", "4294967296"] {
        assert!(read_level(text).is_err());
    }
}
```

```cargo solution
// file: src/lib.rs
use std::num::ParseIntError;

pub fn read_level(text: &str) -> Result<u32, ParseIntError> {
    text.trim().parse()
}
```
