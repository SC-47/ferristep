## 用編號找一筆傷害

卡比巴拉連打了幾場，這次記下四筆傷害。標準攻擊是 5，遇到防禦 2 時，算出來的傷害仍然是 3。用**陣列**把固定筆數、相同型別的值排在一起。寫 `[0, 3, 3, 1]` 就建立一排四個數字。

**索引**是每一項的位置編號，從 0 開始。像第 03 課的小路一樣，位置用 `usize` 表示。用 `history[index]` 取出這個位置的值。

```rust
fn main() {
    let history = [0, 3, 3, 1];
    let index: usize = 0;
    println!("第一筆傷害 {}", history[index]);
}
```

> ⚠️ 直覺陷阱
>
> 「第 1 筆」平常指開頭，但它在陣列的索引是 0。試著從 0 幫這四個值寫上編號。最後一筆的索引是 3。

---

## 只借看需要的那段

**切片**是在原資料上借看一段連續的值。上一課的 `&str` 借看一段文字，這次用 `&[i32]` 讓函式借看一排整數。用 `&history[1..4]` 借看最近三次傷害。像第 05 課的範圍一樣，包含開頭，到了結尾就停。

```rust
fn total(hits: &[i32]) -> i32 {
    let mut sum = 0;
    for hit in hits {
        sum = sum + *hit;
    }
    sum
}

fn main() {
    let history = [0, 3, 3, 1];
    println!("最近三次 {}", total(&history[1..4]));
    println!("全部 {}", total(&history));
}
```

`for hit in hits` 每次借看一筆。用第 10 課修理時見過的 `*` 讀出數字。需要全看時直接借整個陣列，Rust 會把 `&history` 當成 `&[i32]` 傳入。

| 借看的範圍 | 會看到的索引 |
| --- | --- |
| `1..4` | 1、2、3 |
| `3..4` | 3 |
| `4..4` | 沒有，這段是空的 |

---

## 先檢查位置，再借用

玩家輸入的位置可以是有負數的 `i32`。先判斷是不是負數，也要確認開頭沒有大於結尾。假設這份紀錄有四筆，結尾超過 4 就會**越界**，也就是超出可以借看的範圍。確認這些條件後，再用 `as usize` 把位置**轉型**成切片要的 `usize`。這個範例遇到無效範圍會提早交回 0。

```rust
fn total_range(history: &[i32], start: i32, end: i32) -> i32 {
    if start < 0 {
        return 0;
    }
    if end < start {
        return 0;
    }
    if end > history.len() as i32 {
        return 0;
    }

    let recent = &history[start as usize..end as usize];
    let mut sum = 0;
    for hit in recent {
        sum = sum + *hit;
    }
    sum
}

fn main() {
    let history = [0, 3, 3, 1];
    println!("{}", total_range(&history, 1, 4));
    println!("{}", total_range(&history, -1, 4));
}
```

`history.len()` 用 `usize` 交回筆數。這裡只處理很短的遊戲紀錄，筆數放得進 `i32`，所以先把它轉成 `i32` 來比較。切片的條件是開頭不小於 0、結尾不小於開頭，且結尾不超過筆數。

> ⚠️ 直覺陷阱
>
> 想像把負位置擋在起點，可能會猜 `-1` 用 `as usize` 轉完就變成 0。Rust 的轉型會讓它變成很大的數。要拒絕負位置，得在轉型前用原本的 `i32` 判斷。

---

## 自己試試

補上檢查位置和合計的步驟。沿用上一頁對短紀錄的約定，範圍無效就回傳 0。範圍有效時，借看從 `start` 到 `end` 之前的傷害，再呼叫已寫好的 `total`。按 **Ctrl+R** 核對一般區段、空區段、最後一格和無效的範圍。

```exercise
fn total(hits: &[i32]) -> i32 {
    let mut sum = 0;
    for hit in hits {
        sum = sum + *hit;
    }
    sum
}

fn total_range(history: &[i32], start: i32, end: i32) -> i32 {
    todo!()
}
```

```check
fn main() {
    let history = [0, 3, 3, 1];
    assert_eq!(total_range(&history, 1, 4), 7);
    assert_eq!(total_range(&history, 4, 4), 0);
    assert_eq!(total_range(&history, 3, 4), 1);
    assert_eq!(total_range(&history, -1, 3), 0);
    assert_eq!(total_range(&history, 0, -1), 0);
    assert_eq!(total_range(&history, 3, 2), 0);
    assert_eq!(total_range(&history, 2, 5), 0);
    assert_eq!(total_range(&[3], 0, 1), 3);
}
```

```solution
fn total(hits: &[i32]) -> i32 {
    let mut sum = 0;
    for hit in hits {
        sum = sum + *hit;
    }
    sum
}

fn total_range(history: &[i32], start: i32, end: i32) -> i32 {
    if start < 0 {
        return 0;
    }
    if end < start {
        return 0;
    }
    if end > history.len() as i32 {
        return 0;
    }

    total(&history[start as usize..end as usize])
}
```
