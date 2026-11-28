## 先找行號，再看需要哪種值

卡比巴拉的攻擊用 `i32` 表示，防禦也要用 `i32`。如果把防禦寫成小數，編譯器會在程式執行前指出兩邊對不上。按 **Ctrl+R** 看訊息。

```should_fail
fn main() {
    let attack: i32 = 5;
    let defense: i32 = 2.0;
    println!("傷害 {}", attack - defense);
}
```

編譯器指出問題的訊息叫**診斷**。`mismatched types` 是型別對不上。`main.rs:3:24` 指向第 3 行的第 24 個字元，底下的記號指向 `2.0`。`expected i32` 說這個位置需要整數，`found floating-point number` 說這裡寫的是浮點數。遊戲要的防禦值是整數 2，所以把 `2.0` 改成 `2`。

---

## 找到第一個算錯的值

有時程式可以執行，卻和遊戲規則算出不同答案。卡比巴拉已經有 12 點經驗，照規則已經達標，還要打 0 場。假設程式把「還要再打嗎」寫成了 `while xp <= 12`，每場仍加 4 點經驗。把每一步的值寫下來，看看哪裡開始不對。

| 步驟 | 經驗 | 已打場數 | 條件的結果 |
| --- | --- | --- | --- |
| 第一次問 `xp <= 12` | 12 | 0 | 真 |
| 做完第一輪 | 16 | 1 | |
| 再問 `xp <= 12` | 16 | 1 | 假 |

> ⚠️ 直覺陷阱
>
> 電腦能照步驟走完，表示這些步驟能執行。遊戲想讓 12 點就達標，這件事得自己驗證。第一個錯的值是第一次問條件得到的真，後面的 16 點和多打 1 場都是它造成的。

把 `<=` 改成 `<`，第一次問就得到假。用第 06 課的斷言檢查「從 12 點開始要打 0 場」，以後改公式時也能抓到這個錯誤。

---

## 帶得走的觀念

依序做事、替值取名、依條件選步驟、重複做事，以及把步驟拆成函式，都可以用在其他程式語言。換語言時，可以先找這些觀念各自怎麼寫。

在 Rust 裡，`let` 取的名字預設不能指定新值，要能更新就加 `mut`。Rust 也會在編譯時檢查型別，例如 `i32` 的位置填了小數就會指出來。

---

## 專案｜冒險數值計算器

把兩條規則組成一個小計算器。這次讓檢查程式透過參數給數字，試不同的冒險情形。

- 在 `hp_after_hits`，用攻擊 `attack` 減去防禦 `defense` 算每次傷害，最低為 0。從初始血量 `hp` 開始，照 `hits` 指定的次數扣血，每次扣完最低是 0。
- 在 `battles_needed`，從目前經驗 `xp` 開始，每場加 `gain` 點經驗（至少 1 點），算還需要幾場才能到 12 點。

先手算 12 點血連續挨兩下 3 點傷害會剩多少。從 0 點經驗開始，每場得 4 點要打幾場？填好兩處 `todo!()`，按 **Ctrl+R** 用檢查核對。

```exercise
fn hp_after_hits(mut hp: i32, attack: i32, defense: i32, hits: i32) -> i32 {
    todo!()
}

fn battles_needed(mut xp: i64, gain: i64) -> i32 {
    todo!()
}
```

```check
fn main() {
    assert_eq!(hp_after_hits(12, 5, 2, 2), 6);
    assert_eq!(hp_after_hits(12, 5, 2, 4), 0);
    assert_eq!(hp_after_hits(5, 5, 2, 2), 0);
    assert_eq!(hp_after_hits(12, 1, 2, 2), 12);
    assert_eq!(battles_needed(0, 4), 3);
    assert_eq!(battles_needed(9, 2), 2);
    assert_eq!(battles_needed(12, 4), 0);
}
```

```solution
fn hp_after_hits(mut hp: i32, attack: i32, defense: i32, hits: i32) -> i32 {
    let difference = attack - defense;
    let damage = if difference < 0 { 0 } else { difference };
    for hit in 0..hits {
        let remaining = hp - damage;
        hp = if remaining < 0 { 0 } else { remaining };
        println!("挨了第 {} 下，剩餘血量 {hp}", hit + 1);
    }
    hp
}

fn battles_needed(mut xp: i64, gain: i64) -> i32 {
    let mut battles = 0;
    while xp < 12 {
        xp = xp + gain;
        battles = battles + 1;
    }
    println!("還要打 {battles} 場");
    battles
}
```

---

## 自己試試

攻擊原本用 `f64` 寫成 5.0，但傷害規則使用整數。把 `attack` 那行的 `todo!()` 換成 `base_attack`，按 **Ctrl+R** 看型別出錯的位置。再修正 `base_attack` 的型別和值，讓它能放進 `attack`。原有公式會把傷害限制在 0 以上。

第二個空格是「還要再打嗎」的條件。手算從 8 點和 12 點開始各需幾場，再把會多打一場的 `xp <= 12` 改好。按 **Ctrl+R** 核對一般攻擊、零傷害和升級邊界。

```exercise
fn damage(defense: i32) -> i32 {
    let base_attack: f64 = 5.0;
    let attack: i32 = todo!();
    let difference = attack - defense;
    if difference < 0 {
        0
    } else {
        difference
    }
}

fn battles_to_level(mut xp: i64) -> i32 {
    let mut battles = 0;
    while todo!() {
        xp = xp + 4;
        battles = battles + 1;
    }
    battles
}
```

```check
fn main() {
    assert_eq!(damage(2), 3);
    assert_eq!(damage(5), 0);
    assert_eq!(damage(6), 0);
    assert_eq!(battles_to_level(8), 1);
    assert_eq!(battles_to_level(12), 0);
}
```

```solution
fn damage(defense: i32) -> i32 {
    let base_attack: i32 = 5;
    let attack: i32 = base_attack;
    let difference = attack - defense;
    if difference < 0 {
        0
    } else {
        difference
    }
}

fn battles_to_level(mut xp: i64) -> i32 {
    let mut battles = 0;
    while xp < 12 {
        xp = xp + 4;
        battles = battles + 1;
    }
    battles
}
```
