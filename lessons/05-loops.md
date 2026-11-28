## 固定做三次

**迴圈**會重複做一段事。每做一次叫一輪。想知道打倒三隻怪後有多少經驗，可以用 `for` 跑固定次數。

```rust
fn main() {
    let mut xp: i64 = 0;
    for battle in 0..3 {
        xp = xp + 4;
        println!("第 {battle} 輪，累積經驗 {xp}");
    }
}
```

`0..3` 是一個**範圍**，從 0 開始，在 3 之前停。每一輪把範圍中的下一個數字交給名字 `battle`，再做大括號裡的事。

> ⚠️ 直覺陷阱
>
> 日常說「從 0 數到 3」通常會念出 3。Rust 的 `0..3` 只拿到 0、1、2，三輪過後剛好有 12 點經驗。

---

## 沒達標就再做一次

瑪卡巴卡想知道從 1 點經驗開始，要再打幾場才升級。用 `while` 在每輪開始前先問一次條件。答案為真就做一輪，為假就往大括號後面走。

```rust
fn main() {
    let mut xp: i64 = 1;
    let mut battles = 0;
    while xp < 12 {
        xp = xp + 4;
        battles = battles + 1;
    }
    println!("打了 {battles} 場，累積經驗 {xp}");
}
```

經驗依序變成 5、9、13，第三場後就達標了。猜猜從 12 點開始，第一輪會不會執行。

---

## 自己決定何時停

`loop` 會一直重複。用 `break` 跳出整個迴圈，接著做迴圈大括號後面的事。這次在每一輪先看是否已經達標，再決定要不要打下一場。只在條件為真時才需要做事，可以只寫 `if`，省略 `else`。

```rust
fn main() {
    let mut xp: i64 = 8;
    loop {
        if xp >= 12 {
            break;
        }
        xp = xp + 4;
    }
    println!("達標時的經驗 {xp}");
}
```

想像第二次回到 `loop` 開頭時，`xp` 已經是 12。`break` 會在哪一步讓瑪卡巴卡停手？

---

## 只跳過這一輪

瑪卡巴卡巡三個點，編號 0、1、2。第 1 處沒有怪。有怪的兩處各能取得 4 點經驗。用 `continue` 略過這一輪後面的事，直接讓 `for` 去取下一個編號。

```rust
fn main() {
    let mut xp: i64 = 0;
    for spot in 0..3 {
        if spot == 1 {
            continue;
        }
        xp = xp + 4;
    }
    println!("累積經驗 {xp}");
}
```

> ⚠️ 直覺陷阱
>
> 聽見「跳過」可能以為接下來都不用做。`continue` 只跳過當前這輪，所以瑪卡巴卡還會巡編號 2。若寫 `break`，才會跳出整個迴圈。

---

## 自己試試

把 `todo!()` 換成累計場數的步驟。`xp` 是目前的經驗，低於 12 時就用 `while` 再打一場，每場加 4 點經驗。用 `battles` 記住打了幾場，最後一行交出它。檢查會試到剛好達標、超過門檻和原本已達標的情況。

```exercise
fn battles_to_level(mut xp: i64) -> i32 {
    let mut battles = 0;
    todo!();
    battles
}
```

```check
fn main() {
    assert_eq!(battles_to_level(0), 3);
    assert_eq!(battles_to_level(9), 1);
    assert_eq!(battles_to_level(12), 0);
}
```

```solution
fn battles_to_level(mut xp: i64) -> i32 {
    let mut battles = 0;
    while xp < 12 {
        xp = xp + 4;
        battles = battles + 1;
    }
    battles
}
```
