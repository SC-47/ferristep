## 讓型別說明值的種類

**型別**說明一個值是哪種資料、能存哪些值。用 `let 名字: 型別 = 值;` 可以把型別寫出來，冒號後面就是你選的型別。

```rust
fn main() {
    let hp: i32 = 12;
    let damage_adjustment: i32 = -2;
    println!("血量 {hp}，傷害修正 {damage_adjustment}");
}
```

`i32` 是一種**有號整數**。整數沒有小數部分，「有號」表示可以是負數、零或正數。例如防禦造成的傷害修正是 `-2`。把一開始的血量改成 `-2` 也符合 `i32`，但把負血量排除是遊戲規則要做的事。

---

## 整數有上限

每場打倒一隻怪可取得 4 點**經驗**，也就是遊戲記下的練習點數。卡比巴拉從 0 點開始。想像日後把很多場冒險累計起來，測試時可以先放一筆很大的經驗值。

```rust
fn main() {
    let lifetime_xp: i64 = 3_000_000_000;
    println!("累積經驗 {lifetime_xp}");
}
```

`i32` 的範圍是 −2,147,483,648 到 2,147,483,647。`i64` 也是有號整數，範圍更大，可以裝下 30 億。數字中間的底線方便數位數，`3_000_000_000` 就是 `3000000000`。

> ⚠️ 直覺陷阱
>
> 紙上的數字可以一位一位往前加。Rust 的每種整數型別都有上下限，超過上限時也得換一種裝得下的型別。多寫幾個底線只會讓數字好讀。

---

## 用小數記半格

卡比巴拉往右移半格。用 `f64` 表示可以有小數部分的值，這種數字叫**浮點數**。`0.5` 就是半格。

> ⚠️ 直覺陷阱
>
> 心算時，1 加 0.5 很自然就是 1.5。Rust 裡，一個已經是 `i32` 的數和一個 `f64` 的數直接相加會被編譯器擋下。要算小數，可以一開始就把起點寫成 `1.0`，兩個數都用 `f64`。

```rust
fn main() {
    let start: f64 = 1.0;
    let step: f64 = 0.5;
    let position: f64 = start + step;
    println!("{position}");
}
```

---

## 用真假值記一件事

`bool` 是**真假值**的型別，也叫布林值。它只有兩個可能的值，`true` 表示真，`false` 表示假。卡比巴拉起初沒有鑰匙，所以用 `false`。

```rust
fn main() {
    let has_key: bool = false;
    println!("拿到鑰匙了嗎？{has_key}");
}
```

---

## 用一個字元作記號

`char` 用來記**一個字元**，例如一個中文字、一個英文字母或一個標點。用半形單引號把字元包起來。可以用「栗」當地圖上的角色記號。

```rust
fn main() {
    let marker: char = '栗';
    println!("地圖記號 {marker}");
}
```

---

## 用 usize 記大小和位置

卡比巴拉的小路有 8 格，從第 0 格開始數。`usize` 是 Rust 常用來記大小和位置編號的整數型別，只能放零或正整數。

```rust
fn main() {
    let tiles: usize = 8;
    let start_tile: usize = 0;
    println!("共 {tiles} 格，從第 {start_tile} 格出發");
}
```

格子總數是 8，起點的編號是 0。兩個值有各自的名字，即使使用同一種型別，意思也不同。

---

## 自己試試

把每行箭頭後的 `_` 換成合適的型別，再把 `todo!()` 換成指定的值。傷害修正是負 2，位移是半格，還沒有鑰匙，測試用的累積經驗是 30 億。檢查會核對值和型別。

```exercise
fn damage_adjustment() -> _ { todo!() }

fn movement() -> _ { todo!() }

fn has_key() -> _ { todo!() }

fn lifetime_xp() -> _ { todo!() }
```

```check
fn main() {
    let adjustment: i32 = damage_adjustment();
    let movement: f64 = movement();
    let key: bool = has_key();
    let xp: i64 = lifetime_xp();
    assert_eq!(adjustment, -2);
    assert_eq!(movement, 0.5);
    assert_eq!(key, false);
    assert_eq!(xp, 3_000_000_000);
}
```

```solution
fn damage_adjustment() -> i32 { -2 }

fn movement() -> f64 { 0.5 }

fn has_key() -> bool { false }

fn lifetime_xp() -> i64 { 3_000_000_000 }
```
