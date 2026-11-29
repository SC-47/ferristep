## 把角色、裝備和規則分開

第 14 課用方法替角色修改資料。專案越寫越長，可以把相關程式放進一個有名字的區塊，叫 **模組**。例如 `mod player { … }` 在原地寫完整的模組，`mod player;` 則宣告模組，讓 Rust 去找它的內容。

這課的三個宣告寫在 `src/main.rs`，所以 Rust 在同一個資料夾找 `player.rs`、`gear.rs` 和 `balance.rs`。三者和 `main.rs` 一起編成一個 crate。

> ⚠️ 直覺陷阱
>
> 把 `player.rs` 放進 `src` 後，仍要寫 `mod player;`。模組宣告決定這份檔案會接到哪裡。

---

## 用公開方法保護血量

`pub` 把項目開放給能到達它的程式使用。切換檔案看 `Player`。結構本身是公開的，`hp` 欄位仍只有角色模組裡的程式能直接使用。其他模組透過 `new`、`hp` 和 `take_hit` 操作。

`player::Player` 是找到結構的路徑。`use player::Player;` 把名字帶到這一檔，下一行就能寫 `Player::new()`。先算出 8 點攻擊扣 3 點防禦後的傷害，再按 **Ctrl+R**。

```cargo
// file: Cargo.toml
[package]
name = "capybara_game"
version = "0.1.0"
edition = "2021"
// file: src/main.rs
mod balance;
mod gear;
mod player;

use player::Player;

fn main() {
    let mut capybara = Player::new();
    let hit = balance::damage(gear::DART_POWER, gear::CAPE_DEFENSE);
    capybara.take_hit(hit);
    println!("卡比巴拉剩 {} 點血量", capybara.hp());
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
// file: src/gear.rs
pub const DART_POWER: i32 = 8; // 武器：橘之鏢
pub const CAPE_DEFENSE: i32 = 3; // 裝備：溫泉毛巾披風
// file: src/balance.rs
pub fn damage(power: i32, defense: i32) -> i32 {
    (power - defense).max(0)
}
```

`const` 是有名字的固定值。數值和血量操作分開之後，調整溫泉毛巾披風的防禦只需改 `gear.rs`。範例裡的數值都小，`.max(0)` 會取原值和零中較大的那個，讓傷害和血量的底線是零。

---

## 讓編譯器指出欄位的邊界

按 **Ctrl+R** 看 `main.rs` 的診斷。即使 `Player` 公開，`hp` 欄位有自己的公開設定。保留欄位的寫入權在角色模組內，`take_hit` 就能在每次更新時守住血量下限。

```cargo should_fail
// file: Cargo.toml
[package]
name = "capybara_game"
version = "0.1.0"
edition = "2021"
// file: src/main.rs
mod player;

fn main() {
    let mut capybara = player::Player::new();
    capybara.hp = -3;
}
// file: src/player.rs
pub struct Player {
    hp: i32,
}

impl Player {
    pub fn new() -> Self {
        Self { hp: 20 }
    }
}
```

---

## 自己試試

這回由第 43 課的 `src/lib.rs` 提供入口。保留 `player` 模組與 `hp` 欄位的私有設定。請在 `player.rs` 補上公開的 `take_hit`，讓 `lib.rs` 裡的 `hp_after_hit` 可以呼叫它。負傷害當零，血量最低是零，輸入傷害與上頁一樣採用小整數。按 **Ctrl+R** 核對。

```cargo exercise
// file: Cargo.toml
[package]
name = "capybara_game"
version = "0.1.0"
edition = "2021"
// file: src/lib.rs
mod player;

use player::Player;

pub fn hp_after_hit(damage: i32) -> i32 {
    let mut capybara = Player::new();
    capybara.take_hit(damage);
    capybara.hp()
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

    // 在這裡補上 take_hit。
}
```

```cargo check
// file: tests/player.rs
#[test]
fn respects_health_limits() {
    assert_eq!(capybara_game::hp_after_hit(5), 15);
    assert_eq!(capybara_game::hp_after_hit(20), 0);
    assert_eq!(capybara_game::hp_after_hit(25), 0);
    assert_eq!(capybara_game::hp_after_hit(-3), 20);
}
```

```cargo solution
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
```
