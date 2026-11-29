## 先寫下數值規則

第 06 課用 `assert_eq!` 核對數字。現在把這些核對留在專案裡，每次調整橘之鏢和溫泉毛巾披風後，都能用同一套案例重查。

| 案例 | 手算的結果 |
| --- | --- |
| 8 點攻擊遇到 3 點防禦 | 傷害 5 |
| 攻擊力剛好等於防禦 | 傷害 0 |
| 3 點攻擊遇到 8 點防禦 | 傷害 0 |
| 18 點血量回復 5 點，上限是 20 | 回到 20 |

先算出需求的答案，再寫斷言。最後一列跨過上限，只測 10 點血量回復 5 點就看不出來。

> ⚠️ 直覺陷阱
>
> 看到程式算出傷害 -5，就把預期填成 -5，測試會接受原本的錯誤。預期值來自遊戲規則。

---

## 用 cargo test 讀出哪一條規則失敗

`#[test]` 把下方函式標為測試。`cargo test` 會呼叫這些函式，斷言不成立時列出測試名稱與位置。專案根目錄的 `tests/health.rs` 像另一份使用者程式一樣，呼叫 `src/lib.rs` 公開的函式。

| 同一個測試 | 斷言左邊（實際） | 斷言右邊（預期） | 結果 |
| --- | --- | --- | --- |
| 先限制血量，再加回復量 | 23 | 20 | FAILED |
| 將總和限制在上限 | 20 | 20 | ok |

切換到 `tests/health.rs` 看測試。先按 **Ctrl+R** 重現失敗，找 `healing_stops_at_limit`。再改 `src/lib.rs`，把上限套在相加後的總和。提示：`.min(limit)` 取兩個值中較小的那個。數值都是小的非負整數。再次執行，找輸出中的通過數。

```cargo exercise
// file: Cargo.toml
[package]
name = "capybara_game"
version = "0.1.0"
edition = "2021"
// file: src/lib.rs
pub fn heal(hp: u32, amount: u32, limit: u32) -> u32 {
    hp.min(limit) + amount
}
// file: tests/health.rs
use capybara_game::heal;

#[test]
fn healing_stops_at_limit() {
    assert_eq!(heal(18, 5, 20), 20);
}
```

```cargo check
// file: tests/health_cases.rs
use capybara_game::heal;

#[test]
fn heals_below_limit() {
    assert_eq!(heal(10, 5, 20), 15);
}

#[test]
fn respects_exact_limit_and_other_limits() {
    assert_eq!(heal(15, 5, 20), 20);
    assert_eq!(heal(7, 5, 10), 10);
}
```

```cargo solution
// file: src/lib.rs
pub fn heal(hp: u32, amount: u32, limit: u32) -> u32 {
    (hp + amount).min(limit)
}
```

---

## 自己試試

遊戲只讓玩家從第 1 或第 2 級升級。需求是第 1 級需要 100 點經驗，第 2 級需要 200 點，其他級數回傳 `None`。把這份需求寫成一個檢查，第 1、2 級的答案都對，且 0 和 3 這兩個邊界都回傳 `None`，才回傳 `true`。

`cost` 是傳進來的函式。`fn(u32) -> Option<u32>` 表示它吃一個 `u32`，交回可能有經驗點數的結果。寫好一次 `follows_level_rules`，就能用同一套需求判斷不同版本的公式。按 **Ctrl+R**，測試會交給你一份正確公式與幾份有錯的公式。

```cargo exercise
// file: Cargo.toml
[package]
name = "capybara_game"
version = "0.1.0"
edition = "2021"
// file: src/lib.rs
pub fn follows_level_rules(cost: fn(u32) -> Option<u32>) -> bool {
    todo!()
}
```

```cargo check
// file: tests/level_cost.rs
use capybara_game::follows_level_rules;

#[test]
fn accepts_correct_costs() {
    assert!(follows_level_rules(|level| match level {
        1 | 2 => Some(100 * level),
        _ => None,
    }));
}

#[test]
fn catches_wrong_cost_or_boundary() {
    assert!(!follows_level_rules(|level| match level {
        1 | 2 => Some(100),
        _ => None,
    }));
    assert!(!follows_level_rules(|level| match level {
        0..=2 => Some(100 * level),
        _ => None,
    }));
    assert!(!follows_level_rules(|level| match level {
        1..=3 => Some(100 * level),
        _ => None,
    }));
}
```

```cargo solution
// file: src/lib.rs
pub fn follows_level_rules(cost: fn(u32) -> Option<u32>) -> bool {
    cost(0) == None && cost(1) == Some(100) && cost(2) == Some(200) && cost(3) == None
}
```
