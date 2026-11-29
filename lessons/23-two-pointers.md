## 從秤重架的兩端挑裝備

卡比巴拉把橘之鏢和披風放上溫泉倉庫的秤重架。裝備已經從輕到重排好。要挑出恰好能壓下升降台的兩件，先看最輕和最重的一件。這兩個會移動的位置叫**雙指標**。在這裡，指標只是索引。

- **加起來太輕。** 左邊那件連和最重的右邊搭都不夠，配中間任何一件也不夠，所以可以排除左邊這件。左位置往右一格。
- **加起來太重。** 右邊那件連和最輕的左邊搭都超重，配中間任何一件也都超重，所以可以排除右邊這件。右位置往左一格。
- **剛剛好。** 回傳這兩格。等到兩個位置碰頭，只剩同一件就停。

> ⚠️ 直覺陷阱
>
> `[1, 4, 5, 9]` 找 13 時，先比 1 + 9，只有 1 能排除。若兩邊一起往內就丟掉了能和 4 配對的 9。沒排序時，兩端未必是最小和最大，也就無法用這個理由排除任何一端。

---

## 算一次，排除一端

[LeetCode 167 · Two Sum II - Input Array Is Sorted](https://leetcode.com/problems/two-sum-ii-input-array-is-sorted/) 提供已從小排到大的整數，找出兩個能湊出目標的不同位置，依小到大交回**從 1 起算**的位置。題目保證有唯一一組，且要求暫存空間固定。下方遊戲函式先用 Rust 的 0 起算索引，容許無解。交給網站時，兩個位置各加 1，再用第 21 課的方法轉成 `i32`。

用 `[1, 3, 4, 6, 10]` 找 9。兩個指標內的區域始終包含還可能有答案的裝備。

| 左索引 | 右索引 | 總重 | 動作 |
| --- | --- | --- | --- |
| 0 | 4 | 11 | 右端退到 3 |
| 0 | 3 | 7 | 左端進到 1 |
| 1 | 3 | 9 | 交回 `(1, 3)` |

```rust
fn sorted_pair(weights: &[i32], target: i32) -> Option<(usize, usize)> {
    if weights.len() < 2 {
        return None;
    }
    let mut left = 0;
    let mut right = weights.len() - 1;
    while left < right {
        let sum = i64::from(weights[left]) + i64::from(weights[right]);
        if sum < i64::from(target) {
            left += 1;
        } else if sum > i64::from(target) {
            right -= 1;
        } else {
            return Some((left, right));
        }
    }
    None
}

fn main() {
    let pair = sorted_pair(&[1, 3, 4, 6, 10], 9);
    assert_eq!(pair, Some((1, 3)));
    if let Some((left, right)) = pair {
        println!("從 1 起算：{}, {}", left + 1, right + 1);
    }
}
```

最多移動 `n - 1` 次，走訪時間 `O(n)`，只暫存兩個索引和幾個數字，額外空間 `O(1)`。遊戲若先從第 17 課的背包複製一份重量來排序，複製還要 `O(n)` 時間和空間。一種常見的排序做法會把清單反覆對半分，再一層層合回。每層最多掃過全部 `n` 筆，層數大約是能對半分的次數，記成 `log n`，合起來是 `O(n log n)` 時間。排序用的額外空間看採用哪種方法。排序也會改變位置。若要回報原背包索引，可以在排序前把原索引和重量一起記下，或直接用第 22 課的查表做法。

---

## 自己試試

完成已排序清單的 `sorted_pair`。如果同時有多組答案，這個遊戲版本回傳從兩端比較時遇到的第一組。少於兩件直接回傳 `None`，這樣空清單就不會拿 `0 - 1` 當作右索引。按 **Ctrl+R**，檢查哪一端內移、同重配對和找不到的情況。

```exercise
fn sorted_pair(weights: &[i32], target: i32) -> Option<(usize, usize)> {
    todo!()
}
```

```check
fn main() {
    assert_eq!(sorted_pair(&[], 6), None);
    assert_eq!(sorted_pair(&[3], 6), None);
    assert_eq!(sorted_pair(&[3, 3], 6), Some((0, 1)));
    assert_eq!(sorted_pair(&[1, 4, 5, 9], 13), Some((1, 3)));
    assert_eq!(sorted_pair(&[1, 3, 4, 6, 10], 9), Some((1, 3)));
    assert_eq!(sorted_pair(&[1, 2, 3], 5), Some((1, 2)));
    assert_eq!(sorted_pair(&[1, 2, 3], 3), Some((0, 1)));
    assert_eq!(sorted_pair(&[1, 3, 5], 3), None);
}
```

```solution
fn sorted_pair(weights: &[i32], target: i32) -> Option<(usize, usize)> {
    if weights.len() < 2 {
        return None;
    }
    let mut left = 0;
    let mut right = weights.len() - 1;
    while left < right {
        let sum = i64::from(weights[left]) + i64::from(weights[right]);
        if sum < i64::from(target) {
            left += 1;
        } else if sum > i64::from(target) {
            right -= 1;
        } else {
            return Some((left, right));
        }
    }
    None
}
```

試把兩端移動的想法用在 [LeetCode 125 · Valid Palindrome](https://leetcode.com/problems/valid-palindrome/) 上。先用第 11 課的字元觀念，把題目的英文字母統一成小寫，只留字母與數字，再從兩端看每對是否相同。這道題移動兩端前得到的資訊，和裝備總重有什麼不同？
