## 替一段步驟取名字

**函式**是一段取好名字的程式，可以在需要時執行。先替算傷害的步驟取名為 `damage`。要執行它，就寫名字和括號，例如 `damage(5, 2)`。這個動作叫**呼叫**。

```rust
fn damage(attack: i32, defense: i32) -> i32 {
    let difference = attack - defense;
    if difference < 0 {
        0
    } else {
        difference
    }
}

fn main() {
    println!("{}", damage(5, 2));
    println!("{}", damage(2, 5));
}
```

`fn` 開頭的一行寫出函式的名字和它需要的資料。括號內的 `attack` 和 `defense` 叫**參數**，就像預留的兩個名字。呼叫時，給的數字按順序交給這些名字。`-> i32` 表示函式會交回一個 `i32` 整數，這個結果叫**回傳值**。

程式還是從 `main` 開始。第一個呼叫把 5 給 `attack`、2 給 `defense`。第二個呼叫比較小的攻擊和較大的防禦。先猜兩次各算出多少。

---

## 從最後一行交回結果

升級場數也可以取一個名字。這次 `xp` 是目前經驗，`gain` 是每場取得的經驗，約定至少 1 點。最後一行的 `battles` 沒有分號，函式就把這個數字交回呼叫它的地方。

```rust
fn battles_to_level(mut xp: i64, gain: i64) -> i32 {
    let mut battles = 0;
    while xp < 12 {
        xp = xp + gain;
        battles = battles + 1;
    }
    battles
}

fn main() {
    let needed = battles_to_level(0, 4);
    println!("還要 {needed} 場");
}
```

> ⚠️ 直覺陷阱
>
> 你看到螢幕上有答案，可能以為程式的其他地方也收到了它。`println!` 負責顯示文字。這裡讓 `needed` 得到數字的是函式最後那行 `battles`。加上分號就不會從這一行交回數字，編譯器會指出結果和 `-> i32` 對不上。

---

## 提早交回結果

`return` 可以立刻交回結果，結束這一次函式執行。防禦大過攻擊時，可以直接交回 0。其餘情況照常走到最後一行。

```rust
fn damage(attack: i32, defense: i32) -> i32 {
    if attack < defense {
        return 0;
    }
    attack - defense
}

fn main() {
    let hit = damage(5, 2);
    println!("傷害 {hit}");
}
```

改用攻擊 1、防禦 2 來想一遍。程式會執行到最後一行的減法嗎？

---

## 用斷言核對結果

**斷言**是程式裡的一道檢查。`assert_eq!(算出的值, 預期的值);` 比較兩邊是否相等。相等就往下走，兩邊不同就停下來並報出兩個值。

```rust
fn damage(attack: i32, defense: i32) -> i32 {
    if attack < defense {
        return 0;
    }
    attack - defense
}

fn main() {
    assert_eq!(damage(5, 2), 3);
    assert_eq!(damage(1, 2), 0);
    println!("兩個傷害結果都對");
}
```

一般攻擊和防禦擋完是兩種情形。挑在規則轉折處或剛跨過轉折的數字來檢查，叫做測**邊界案例**。哪一行斷言能抓到「照減，讓傷害變成負數」的錯誤？

---

## 自己試試

完成 `damage`，讓防禦扣完的傷害最低是 0。起始程式裡的 `wrong_damage` 會直接相減。請挑一個非負攻擊值填入 `edge_attack`，讓防禦為 2 時，錯誤公式會算錯，而你的公式會算出 0。再把 `check_edge` 裡的空格換成 `assert_eq!`，呼叫你的公式來檢查這組數字。

```exercise
fn wrong_damage(attack: i32, defense: i32) -> i32 {
    attack - defense
}

fn damage(attack: i32, defense: i32) -> i32 {
    todo!()
}

fn edge_attack() -> i32 {
    todo!()
}

fn check_edge() {
    todo!();
}
```

```check
fn main() {
    assert_eq!(damage(5, 2), 3);
    assert_eq!(damage(2, 2), 0);
    assert_eq!(damage(1, 2), 0);
    let attack = edge_attack();
    assert_eq!(attack >= 0, true);
    assert_eq!(damage(attack, 2), 0);
    assert_eq!(wrong_damage(attack, 2) < 0, true);
    check_edge();
}
```

```solution
fn wrong_damage(attack: i32, defense: i32) -> i32 {
    attack - defense
}

fn damage(attack: i32, defense: i32) -> i32 {
    if attack < defense {
        return 0;
    }
    attack - defense
}

fn edge_attack() -> i32 {
    1
}

fn check_edge() {
    assert_eq!(damage(edge_attack(), 2), 0);
}
```
