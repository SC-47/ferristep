## 先決定哪些列可以留下

同一座橘子橋可能在一秒內死兩次。這兩筆的座標與原因相同，仍各有自己的事件編號。一場測試有一個回合編號，事件編號只在該回合內使用，所以用「回合、事件」一起辨認一筆紀錄。

| 狀況 | 處理方式 |
| --- | --- |
| 缺少必要的時間或 x 座標 | 跳過，另計一筆缺值 |
| 同一回合的同一事件又出現 | 保留輸入順序中的第一筆完整紀錄 |
| 兩個不同事件在同一位置 | 都留下 |
| x 是 0 | 留下，這是地圖的左邊界 |

> ⚠️ 直覺陷阱
>
> 空白只是沒有記到座標。把它補成 0 會憑空在地圖左邊新增一次死亡。

---

## 留下清理筆數，再按時間排序

先數輸入有幾筆，再數缺值和重複各移除了幾筆。每筆只歸到一種結果，所以可以核對「輸入 = 保留 + 缺值 + 重複」。若第一次出現某編號就是缺值，還能接受後來的完整紀錄。

```rust
fn main() {
    let mut events = [(30, 7), (10, 4), (20, 9), (20, 2)];
    events.sort_by_key(|&(time, id)| (time, id));
    assert_eq!(events, [(10, 4), (20, 2), (20, 9), (30, 7)]);
    println!("{events:?}");
}
```

這一份資料的時間是從回合開始算起的秒數。排序時先比秒數，秒數相同再比編號，讓輸出順序固定。若要比真實日期，先統一成 `YYYY-MM-DD` 且月、日補足兩位，文字順序就能對應日期先後。沿用上一課的 Cargo 專案，把事件名稱前後空白去掉，再把同一種事件的別名換成一致的名稱。若同一天有兩個不同的完整股價，先列出兩筆供查核，確認來源後才留下要使用的一筆。缺收盤價的日期也要在清理報告留下，之後畫圖會用到。

---

## 自己試試

這份小 CSV 只有一個回合，各欄依序是事件編號、秒數和 x 座標。起始程式將空白的數值欄轉成 `None`，其他欄位格式都已確認。完成 `clean`，依前兩頁的規則交出保留紀錄、缺值筆數及重複筆數。按秒數及編號決定輸出順序。按 **Ctrl+R** 檢查。

```exercise
use std::collections::HashSet;

fn rows(input: &str) -> impl Iterator<Item = (u32, Option<u32>, Option<i32>)> + '_ {
    input.lines().skip(1).map(|line| {
        let fields: Vec<_> = line.split(',').map(str::trim).collect();
        (fields[0].parse().unwrap(), fields[1].parse().ok(), fields[2].parse().ok())
    })
}

fn clean(input: &str) -> (Vec<(u32, u32, i32)>, usize, usize) {
    todo!()
}
```

```check
fn main() {
    let input = "id,time,x\n3,30, \n2,20,0\n1,10,0\n3,20,0\n2,5,9\n4,,1\n1,,2";
    let (kept, missing, duplicate) = clean(input);
    assert_eq!(kept, vec![(1, 10, 0), (2, 20, 0), (3, 20, 0)]);
    assert_eq!((missing, duplicate), (3, 1));
    assert_eq!(kept.len() + missing + duplicate, input.lines().count() - 1);
    assert_eq!(clean("id,time,x"), (vec![], 0, 0));
}
```

```solution
use std::collections::HashSet;

fn rows(input: &str) -> impl Iterator<Item = (u32, Option<u32>, Option<i32>)> + '_ {
    input.lines().skip(1).map(|line| {
        let fields: Vec<_> = line.split(',').map(str::trim).collect();
        (fields[0].parse().unwrap(), fields[1].parse().ok(), fields[2].parse().ok())
    })
}

fn clean(input: &str) -> (Vec<(u32, u32, i32)>, usize, usize) {
    let mut seen = HashSet::new();
    let mut kept = Vec::new();
    let mut missing = 0;
    let mut duplicate = 0;
    for (id, time, x) in rows(input) {
        let (Some(time), Some(x)) = (time, x) else {
            missing += 1;
            continue;
        };
        if seen.insert(id) {
            kept.push((id, time, x));
        } else {
            duplicate += 1;
        }
    }
    kept.sort_by_key(|&(id, time, _)| (time, id));
    (kept, missing, duplicate)
}
```
