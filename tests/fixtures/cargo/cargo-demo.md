## 用 Cargo 執行測試

修正兩個檔案，讓 `steps(2)` 算出 4。

```cargo exercise
// file: Cargo.toml
[package]
name = "step_demo"
version = "0.1.0"
edition = "2021"
// file: src/lib.rs
mod stride;

pub fn steps(laps: u32) -> u32 {
    stride::length() + laps
}
// file: src/stride.rs
pub fn length() -> u32 {
    1
}
```

```cargo check
// file: tests/steps.rs
#[test]
fn counts_two_laps() {
    assert_eq!(step_demo::steps(2), 4);
}
```

```cargo solution
// file: src/lib.rs
mod stride;

pub fn steps(laps: u32) -> u32 {
    stride::length() * laps
}
// file: src/stride.rs
pub fn length() -> u32 {
    2
}
```

---

## 從程式進入點呼叫函式庫

```cargo
// file: Cargo.toml
[package]
name = "step_demo"
version = "0.1.0"
edition = "2021"
// file: src/main.rs
fn main() {
    println!("{}", step_demo::steps(2));
}
// file: src/lib.rs
pub fn steps(laps: u32) -> u32 {
    2 * laps
}
```

---

## 觀察跨檔案的錯誤位置

```cargo should_fail
// file: Cargo.toml
[package]
name = "step_demo"
version = "0.1.0"
edition = "2021"
// file: src/main.rs
mod stride;
fn main() {}
// file: src/stride.rs
pub fn length() -> u32 {
    "two"
}
```

---

## 開窗範例只由教材檢查編譯

```cargo window
// file: Cargo.toml
[package]
name = "step_window"
version = "0.1.0"
edition = "2021"
// file: src/main.rs
fn main() {
    panic!("The course test must build this program without running it.");
}
```
