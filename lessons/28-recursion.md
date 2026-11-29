## 剩下的戰利品交給同一個函式

卡比巴拉依序撿到重 2 的橘之鏢、重 5 的溫泉毛巾披風、重 3 的浮湯草環。結算畫面要按相反順序顯示重量。用第 06 課的呼叫與回傳，可以這樣做：每次先記住第一件，把剩下的交給同一個函式，等它回來才把第一件寫進結果。

函式呼叫自己叫**遞迴**。寫的時候先回答兩件事。

- **在哪裡停？** 沒有任何戰利品時直接 `return;`。這是**停止條件**，也就是這次不用再呼叫自己。
- **怎麼變小？** 還有東西時，只交出從索引 1 開始的切片。每呼叫一次就少處理一件，終會走到空切片。

| 順序 | 這次做的事 | 顯示清單 |
| --- | --- | --- |
| 1 | 記住 2，呼叫處理 `[5, 3]` | 空 |
| 2 | 記住 5，呼叫處理 `[3]` | 空 |
| 3 | 記住 3，呼叫處理 `[]` | 空 |
| 4 | 空切片，直接回傳 | 空 |
| 5 | 回到第 3 次，放入 3 | `[3]` |
| 6 | 回到第 2 次，放入 5 | `[3, 5]` |
| 7 | 回到第 1 次，放入 2 | `[3, 5, 2]` |

---

## 回來以後才把重量放進清單

用一份 `Vec` 裝結果，每次呼叫都把同一份清單的修改權往下借。呼叫 `record_reverse(&weights[1..], out)` 時，Rust 會暫時把 `out` 的修改權借給裡面的呼叫。回來時該次借用結束，外層才能接著用 `out.push(first)`。回想第 10 課，同一時間只有一處能用這份修改權。

```rust
fn record_reverse(weights: &[i32], out: &mut Vec<i32>) {
    if weights.is_empty() {
        return;
    }
    let first = weights[0];
    record_reverse(&weights[1..], out);
    out.push(first);
}

fn main() {
    let weights = [2, 5, 3];
    let mut display = Vec::new();
    record_reverse(&weights, &mut display);
    assert_eq!(display, vec![3, 5, 2]);
    println!("{display:?}");
}
```

> ⚠️ 直覺陷阱
>
> 每次都用名字 `first`，容易猜最後的 3 會蓋掉 2 和 5。回想第 08 課，每個尚未回傳的呼叫都在記憶體的堆疊上留著自己的暫用資料，回來就能讀到那一次的 `first`。空切片那次返回時，只收回它自己的暫用空間。

每件讀一次、放入一次，時間 `O(n)`。結果清單另計。最深時有 `n + 1` 次呼叫還沒完成，每次留固定大小的資料，額外空間 `O(n)`。若把 `push` 搬到呼叫之前，試猜結果會是什麼順序。

---

## 題目也可以每回縮小一點

[LeetCode 342 · Power of Four](https://leetcode.com/problems/power-of-four/) 問一個整數能不能從 1 開始，每次乘 4 得到。把乘法倒過來看。等於 1 就成功；小於 1 或除以 4 有餘數就失敗。其餘情況把數字除以 4，交給同一個函式判斷。特別先擋 0，因為 0 除以 4 仍是 0，永遠縮不到 1。

| 這次收到 | 做法 | 最後回傳 |
| --- | --- | --- |
| 64 | 呼叫處理 16 | `true` |
| 16 | 呼叫處理 4 | `true` |
| 4 | 呼叫處理 1 | `true` |
| 1 | 停止，先交回 | `true` |

```rust
struct Solution;

impl Solution {
    pub fn is_power_of_four(n: i32) -> bool {
        if n == 1 {
            return true;
        }
        if n < 1 || n % 4 != 0 {
            return false;
        }
        Solution::is_power_of_four(n / 4)
    }
}

fn main() {
    assert_eq!(Solution::is_power_of_four(64), true);
    assert_eq!(Solution::is_power_of_four(8), false);
    assert_eq!(Solution::is_power_of_four(0), false);
    assert_eq!(Solution::is_power_of_four(-4), false);
    println!("四的次方核對通過");
}
```

最後一行省略 `return`，把縮小後的結果照原樣交回上一層。對正整數，每次縮到四分之一，和第 27 課反覆砍半的成本同樣記作 `O(log n)`，這裡的 `n` 是整數大小。每層保留固定大小的呼叫資料，額外空間也是 `O(log n)`。小於 1 的情形一開始就結束。

---

## 自己試試

完成 `record_reverse`。借來的 `out` 可能已有重量，保留原內容，把新的重量反向接在尾端。請用自我呼叫，讓每次呼叫都處理更短的切片，並在回傳途中才新增重量。按 **Ctrl+R** 檢查空切片、單件、兩件同重和原本已有內容的輸出清單。

```exercise
fn record_reverse(weights: &[i32], out: &mut Vec<i32>) {
    todo!()
}
```

```check
fn main() {
    let mut out = Vec::new();
    record_reverse(&[], &mut out);
    assert_eq!(out, Vec::<i32>::new());
    record_reverse(&[2, 5, 3], &mut out);
    assert_eq!(out, vec![3, 5, 2]);
    record_reverse(&[8], &mut out);
    assert_eq!(out, vec![3, 5, 2, 8]);
    record_reverse(&[4, 4, 1], &mut out);
    assert_eq!(out, vec![3, 5, 2, 8, 1, 4, 4]);
    record_reverse(&[], &mut out);
    assert_eq!(out, vec![3, 5, 2, 8, 1, 4, 4]);
}
```

```solution
fn record_reverse(weights: &[i32], out: &mut Vec<i32>) {
    if weights.is_empty() {
        return;
    }
    let first = weights[0];
    record_reverse(&weights[1..], out);
    out.push(first);
}
```
