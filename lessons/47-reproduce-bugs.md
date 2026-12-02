## 把出錯的遊玩過程縮短

測試者回報卡比巴拉倒在泉邊，後來重生時血量不對。先記下起始血量、事件順序、原本期待的結果和實際看到的結果。能用同樣的步驟再看到錯誤，就叫**重現**。

把走路、換披風、等動畫等事件一個個去掉，每去一個就重跑。這次只要從 5 點血量開始，接著受兩次傷，就能在重生前看到錯誤。這份保留下來的最短事件順序就是本次的重現案例。

---

## 找到第一次偏離

規則是受傷後血量最低為 0。血量是 0 時角色已倒下，後續傷害不改血量。先用第 07 課的方法，在每次更新後暫時印出血量，從第一步開始逐列核對。

| 步驟 | 預期血量 | 有錯的版本 |
| --- | --- | --- |
| 起始 | 5 | 5 |
| 受到 5 點傷害 | 0 | 0 |
| 倒下後又受到 2 點傷害 | 0 | -2 |

第二次受傷時，程式仍執行了扣血。再試一個更短的邊界案例：若第一次受到 6 點傷害，一步就跌到 -1。兩個案例都指向同一條更新規則。

> ⚠️ 直覺陷阱
>
> 「重生時血量怪怪的」描述的是看到問題的時刻。往回找第一次偏離，才知道這次先查扣血。刪掉失敗測試只會少查一條規則。

---

## 自己試試

`Player` 保留私有血量。先讀 `tests/repro.rs`，按 **Ctrl+R** 重現兩次受傷的問題。修正 `take_hit`，傷害是小的非負整數，血量底線是 0。接著確認重生後能再受傷。留下重現測試，往後再改數值時仍能核對。

`pub mod player;` 讓其他 crate（例如測試）也能沿著 `capybara_game::player::Player` 找到角色。一般遊戲流程和重現測試都走同一個方法。

```cargo exercise
// file: Cargo.toml
[package]
name = "capybara_game"
version = "0.1.0"
edition = "2021"
// file: src/lib.rs
pub mod player;
// file: src/player.rs
pub struct Player {
    hp: i32,
}

impl Player {
    pub fn new() -> Self {
        Self { hp: 5 }
    }

    pub fn hp(&self) -> i32 {
        self.hp
    }

    pub fn take_hit(&mut self, damage: i32) {
        self.hp -= damage;
    }

    pub fn revive(&mut self) {
        if self.hp == 0 {
            self.hp = 5;
        }
    }
}
// file: tests/repro.rs
use capybara_game::player::Player;

#[test]
fn a_second_hit_cannot_reduce_health_below_zero() {
    let mut player = Player::new();
    player.take_hit(5);
    assert_eq!(player.hp(), 0);
    player.take_hit(2);
    assert_eq!(player.hp(), 0);
}
```

```cargo check
// file: tests/revival.rs
use capybara_game::player::Player;

#[test]
fn can_fight_again_after_revival() {
    let mut player = Player::new();
    player.take_hit(6);
    assert_eq!(player.hp(), 0);
    player.revive();
    assert_eq!(player.hp(), 5);
    player.take_hit(1);
    assert_eq!(player.hp(), 4);
}

#[test]
fn living_player_does_not_refill_by_reviving() {
    let mut player = Player::new();
    player.take_hit(2);
    player.revive();
    assert_eq!(player.hp(), 3);
}
```

```cargo solution
// file: src/player.rs
pub struct Player {
    hp: i32,
}

impl Player {
    pub fn new() -> Self {
        Self { hp: 5 }
    }

    pub fn hp(&self) -> i32 {
        self.hp
    }

    pub fn take_hit(&mut self, damage: i32) {
        self.hp = (self.hp - damage).max(0);
    }

    pub fn revive(&mut self) {
        if self.hp == 0 {
            self.hp = 5;
        }
    }
}
```
