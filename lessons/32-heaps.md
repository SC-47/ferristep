## 先播時間最早的事件

卡比巴拉安排溫泉煙火。在第 8 秒落橘子，第 3 秒噴蒸氣，第 3 秒也響鈴。同秒先播事件編號較小的一筆。遊戲進行中還可能加入新事件，每次只需要知道下一筆。

這一課的**堆積**是用來決定取出順序的資料結構。第 08 課也用「堆積」指一塊記憶體，兩處說的是不同的觀念。Rust 的 `BinaryHeap` 預設把最大值放在最容易拿到的位置。`push` 加入項目，`peek` 借看下一筆，`pop` 取出下一筆，空了就回傳 `None`。

時間要先拿最小值，可以用 `Reverse(value)` 把比較方向倒過來。把事件存成 `(時間, 編號)` 這一對數字，先比較時間，同時間才比較編號。用 `Reverse((時間, 編號))` 會先取出時間最小，且同時間編號最小的事件。

| 動作 | peek 借看的下一筆 |
| --- | --- |
| 加入 (8, 0) | (8, 0) |
| 加入 (3, 2) | (3, 2) |
| 加入 (3, 1) | (3, 1) |
| 取出 (3, 1) | (3, 2) |
| 取出 (3, 2) | (8, 0) |

> ⚠️ 直覺陷阱
>
> 用預設的 `BinaryHeap` 會先拿到第 8 秒的事件。堆積只保證下一次 `pop` 取出的優先項目，逐項讀取堆積時可能看到亂序。

---

## 留下最大的 k 筆

[LeetCode 215 · Kth Largest Element in an Array](https://leetcode.com/problems/kth-largest-element-in-an-array/) 要找一串數字從大到小數第 `k` 個的值，重複值各占一個位置。把它想成試玩榜上第 `k` 名的分數。每收到一筆，就用最小值優先的堆積，留下看過的前 `k` 名。超過 `k` 筆便取掉其中最小的。最後留下的最小值，就是第 `k` 名。

分數依序是 5、2、8、8，找第 2 名。表裡把留下的值從小到大寫，方便閱讀。

| 讀到 | 移掉 | 留下 | 目前最小 |
| --- | --- | --- | --- |
| 5 | 無 | 5 | 5 |
| 2 | 無 | 2、5 | 2 |
| 8 | 2 | 5、8 | 5 |
| 8 | 5 | 8、8 | 8 |

```rust
use std::cmp::Reverse;
use std::collections::BinaryHeap;

fn kth_largest(scores: &[i32], k: usize) -> Option<i32> {
    if k == 0 || k > scores.len() {
        return None;
    }
    let mut leaders = BinaryHeap::new();
    for &score in scores {
        leaders.push(Reverse(score));
        if leaders.len() > k {
            leaders.pop();
        }
    }
    let &Reverse(score) = leaders.peek().unwrap();
    Some(score)
}

fn main() {
    assert_eq!(kth_largest(&[5, 2, 8, 8], 2), Some(8));
    assert_eq!(kth_largest(&[5, 2, 8, 8], 3), Some(5));
    println!("試玩榜核對通過");
}
```

`let &Reverse(score)` 從借來的包裝讀出分數。已確認 `1 <= k <= scores.len()`，最後一定有 `k` 筆，所以 `unwrap()` 會成功。堆積有 `s` 筆時，放入或取出最多調整約 `log s` 步，借看只需一步。上面每筆最多放一次、取一次，堆積最多 `k + 1` 筆，時間 `O(n log(k + 1))`，額外空間 `O(k)`。若 `k` 遠小於 `n`，每次只要整理這個小堆積，省去整張榜排序的工作。

---

## 自己試試

完成 `upcoming`。事件以 `(時間, 編號)` 表示，請用 `BinaryHeap` 和 `Reverse` 取出前 `count` 筆。每筆輸入都要算進排程，同時間依編號遞增。事件先取空就提早結束。按 **Ctrl+R** 核對亂序、同秒、空清單、取零筆和提早取空。可以先把全部事件交給 `BinaryHeap::from`，它可以直接把一個 `Vec` 整理成堆積。

```exercise
use std::cmp::Reverse;
use std::collections::BinaryHeap;

fn upcoming(events: &[(u32, u32)], count: usize) -> Vec<(u32, u32)> {
    todo!()
}
```

```check
fn main() {
    let events = [(8, 0), (3, 2), (3, 1), (5, 4), (3, 1)];
    assert_eq!(upcoming(&events, 2), vec![(3, 1), (3, 1)]);
    assert_eq!(upcoming(&events, 20), vec![(3, 1), (3, 1), (3, 2), (5, 4), (8, 0)]);
    assert_eq!(upcoming(&events, 0), vec![]);
    assert_eq!(upcoming(&[], 5), vec![]);
    assert_eq!(upcoming(&[(0, 4)], 1), vec![(0, 4)]);
}
```

```solution
use std::cmp::Reverse;
use std::collections::BinaryHeap;

fn upcoming(events: &[(u32, u32)], count: usize) -> Vec<(u32, u32)> {
    if count == 0 {
        return Vec::new();
    }
    let items: Vec<_> = events.iter().map(|&event| Reverse(event)).collect();
    let mut waiting = BinaryHeap::from(items);
    let mut result = Vec::new();
    for _ in 0..count {
        let Some(Reverse(event)) = waiting.pop() else { break; };
        result.push(event);
    }
    result
}
```

整批 `BinaryHeap::from` 可在 `O(n)` 時間建好，再每筆花最多 `O(log(n + 1))` 時間取出需要的事件。取 `t` 筆的總時間是 `O(n + t log(n + 1))`，結果以外的堆積占 `O(n)` 空間。

[LeetCode 621 · Task Scheduler](https://leetcode.com/problems/task-scheduler/) 中，同類任務執行後要等幾個時段才能再執行，目標是讓全部任務儘早完成。可以想想每類任務何時能回來待命，以及待命任務裡應先選哪一類。[LeetCode 703 · Kth Largest Element in a Stream](https://leetcode.com/problems/kth-largest-element-in-a-stream/) 是試玩榜陸續收到新分數的版本。[LeetCode 295 · Find Median from Data Stream](https://leetcode.com/problems/find-median-from-data-stream/) 居中值會跟著新數字變動，試著分開保存較小的一半和較大的一半。
