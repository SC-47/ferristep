## 合併暖湯的生效時段

卡比巴拉泡了好幾次溫泉，每次都獲得「暖湯」增益（buff）。同一時刻有兩份暖湯時，效果也只算一份。要在畫面上顯示哪些時候有暖湯，就把重疊的時段合在一起。

**區間**用起點和終點表示一段範圍。暖湯用**閉區間** `[開始, 結束]`，兩端都算在生效時間內。兩段若共用一個端點，那一刻也同時生效。合併區間題採用相同規則，要把重疊的區間合成互不重疊的時段。[LeetCode 56 · Merge Intervals](https://leetcode.com/problems/merge-intervals/)

先依開始時間排序，再從左到右讀。若新段的開始在最後一段的結束之前或剛好相等，就把最後一段的結束更新成兩者中較晚的那個。若新段開始得更晚，中間有空檔。後面的開始時間只會更晚，可以另開一段。

---

## 逐段追蹤暖湯何時生效

收到的時段是 `[8, 9]、[3, 6]、[1, 3]、[2, 2]`。下表依起點排序。

| 讀到的時段 | 怎麼處理 | 已合併的時段 |
| --- | --- | --- |
| [1, 3] | 第一段，直接放入 | [1, 3] |
| [2, 2] | 已在上一段裡 | [1, 3] |
| [3, 6] | 共用第 3 秒，延長到 6 | [1, 6] |
| [8, 9] | 第 6 秒後有空檔，另開一段 | [1, 6]、[8, 9] |

> ⚠️ 直覺陷阱
>
> 讀到 `[2, 2]` 時，若直接用新的終點 2 取代原本的 3，就少算了一截暖湯。合併要取較晚的終點，才能保留兩段原有的生效時間。

---

## 測試時段先選較早結束的

溫泉只有一口池。要輪流測試幾個暖湯配方，想保留最多段互不衝突的預約。預約用**半開區間** `[開始, 結束)`，包含開始，到結束那一刻就釋出。因此 `[2, 4)` 和 `[4, 6)` 可以接著排。刪除區間題也允許首尾相接，問最少要刪幾段。總段數減去最多可保留的段數，就是答案。[LeetCode 435 · Non-overlapping Intervals](https://leetcode.com/problems/non-overlapping-intervals/)

先按結束時間排序，每次從能接上的時段中挑最早結束的。若某份最多段的排程先選了另一段，可以把它的第一段換成最早結束的那段。替換後不會延誤後面的時段，段數也一樣多。剩下的空檔再用同一個理由繼續選，這是第 40 課的貪婪做法。

| 依結束時間讀 | 動作 | 最近的結束 |
| --- | --- | --- |
| [2, 4) | 保留 | 4 |
| [4, 6) | 剛好接上，保留 | 6 |
| [1, 7) | 和已選的時段重疊，略過 | 6 |
| [6, 8) | 剛好接上，保留 | 8 |

> ⚠️ 直覺陷阱
>
> 先選最早開始的 `[1, 7)` 會擋住其他三段。合併暖湯時端點相等要接成一段，排預約時端點相等則能保留兩段。兩題各有自己的端點規則。

---

## 用起點或終點當排序依據

用 `(開始, 結束)` 存每段。`sort_by_key` 讓我們挑排序依據。`|(start, _)| *start` 從借來的一對數字中複製起點，`_` 略過終點。`last_mut()` 向結果清單借最後一格來改，若還沒放入任何區間就得到 `None`。

```rust
fn merge_buffs(buffs: &[(i32, i32)]) -> Vec<(i32, i32)> {
    let mut sorted = buffs.to_vec();
    sorted.sort_by_key(|(start, _)| *start);
    let mut merged: Vec<(i32, i32)> = Vec::new();

    for (start, end) in sorted {
        if let Some((_, last_end)) = merged.last_mut() {
            if start <= *last_end {
                *last_end = (*last_end).max(end);
                continue;
            }
        }
        merged.push((start, end));
    }
    merged
}

fn max_bookings(bookings: &[(i32, i32)]) -> usize {
    let mut sorted = bookings.to_vec();
    sorted.sort_by_key(|(_, end)| *end);
    let mut last_end = None;
    let mut kept = 0;

    for (start, end) in sorted {
        if let Some(previous_end) = last_end {
            if start < previous_end {
                continue;
            }
        }
        last_end = Some(end);
        kept += 1;
    }
    kept
}

fn main() {
    let buffs = [(8, 9), (3, 6), (1, 3), (2, 2)];
    assert_eq!(merge_buffs(&buffs), vec![(1, 6), (8, 9)]);
    let bookings = [(6, 8), (1, 7), (4, 6), (2, 4)];
    let removed = bookings.len() - max_bookings(&bookings);
    assert_eq!(removed, 1);
    println!("暖湯合併成兩段，預約可保留三段");
}
```

兩種做法都先排序，再掃過 `n` 個時段一次。排序所需的比較次數長得較快，總時間對 `n ≥ 2` 是 `O(n log n)`。這裡用 `to_vec()` 複製時段再排，複本和排序暫存合計至多需要 `O(n)` 額外空間。合併的回傳清單不計入其中。

---

## 自己試試

完成 `merge_buffs` 和 `max_bookings`。前者以閉區間合併暖湯，交回依開始時間排列的結果，允許開始等於結束。後者用半開區間計算能保留的最多預約數，每段的開始嚴格早於結束。輸入可以是空清單，也可能未排序。按 **Ctrl+R** 核對包含、交疊連成一段、端點相接和最早開始反而擋住其他時段的情況。

```exercise
fn merge_buffs(buffs: &[(i32, i32)]) -> Vec<(i32, i32)> {
    todo!()
}

fn max_bookings(bookings: &[(i32, i32)]) -> usize {
    todo!()
}
```

```check
fn main() {
    assert_eq!(merge_buffs(&[]), vec![]);
    assert_eq!(merge_buffs(&[(8, 9), (3, 6), (1, 3), (2, 2)]), vec![(1, 6), (8, 9)]);
    assert_eq!(merge_buffs(&[(4, 5), (1, 2), (2, 4), (2, 2)]), vec![(1, 5)]);
    assert_eq!(merge_buffs(&[(0, 0), (-2, -1)]), vec![(-2, -1), (0, 0)]);
    assert_eq!(max_bookings(&[]), 0);
    assert_eq!(max_bookings(&[(6, 8), (1, 7), (4, 6), (2, 4)]), 3);
    assert_eq!(max_bookings(&[(-5, -2), (-2, 1), (-5, -2)]), 2);
    assert_eq!(max_bookings(&[(0, 4), (1, 3), (2, 5)]), 1);
}
```

```solution
fn merge_buffs(buffs: &[(i32, i32)]) -> Vec<(i32, i32)> {
    let mut sorted = buffs.to_vec();
    sorted.sort_by_key(|(start, _)| *start);
    let mut merged: Vec<(i32, i32)> = Vec::new();

    for (start, end) in sorted {
        if let Some((_, last_end)) = merged.last_mut() {
            if start <= *last_end {
                *last_end = (*last_end).max(end);
                continue;
            }
        }
        merged.push((start, end));
    }
    merged
}

fn max_bookings(bookings: &[(i32, i32)]) -> usize {
    let mut sorted = bookings.to_vec();
    sorted.sort_by_key(|(_, end)| *end);
    let mut last_end = None;
    let mut kept = 0;

    for (start, end) in sorted {
        if let Some(previous_end) = last_end {
            if start < previous_end {
                continue;
            }
        }
        last_end = Some(end);
        kept += 1;
    }
    kept
}
```
