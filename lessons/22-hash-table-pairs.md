## 問背包有沒有差的那幾公斤

卡比巴拉要替溫泉渡船配好兩件總重 9 的裝備。拿起重 4 的慢游荷葉披風，就知道另一件必須重 5。上一課會逐對試。這次用第 18 課的 `HashMap` 當**雜湊表**，用重量當鍵、位置當值，只記左邊已看過的裝備。每次先用目標減掉目前重量，算出還缺多少，再拿這個數字查表。

找不到時，用 `entry(weight).or_insert(index)` 記住這個重量第一次出現的位置。反過來先寫再查，恰好是目標一半的物品就可能跟自己湊成一對。

> ⚠️ 直覺陷阱
>
> 目標 8，清單只有 `[4]`。先查時表是空的，所以沒有搭檔。等另一件重 4 的裝備出現，才有兩個不同的位置可以配成一組。

---

## 查到就交回兩個位置

[LeetCode 1 · Two Sum](https://leetcode.com/problems/two-sum/) 需要兩個原始索引。這次遊戲版從左向右掃，**先選最早配得成的右位置**。若它有好幾個左搭檔，選最早出現的那一件。例如 `[2, 3, 7, 8]` 找 10，先遇到的是 `(1, 2)`。上課的逐對法會先找到 `(0, 3)`，因為它先挑最小的左位置。網站保證只有一組，兩種順序都會交回同一對。

用 `[2, 3, 3, 6]` 找 9。表中用「重量 → 索引」記錄，遇到 6 時查到第一件重 3 的裝備。

| 索引 | 重量 | 要找 | 查表後 |
| --- | --- | --- | --- |
| 0 | 2 | 7 | 記 2 → 0 |
| 1 | 3 | 6 | 記 3 → 1 |
| 2 | 3 | 6 | 保留 3 → 1 |
| 3 | 6 | 3 | 交回 `(1, 3)` |

`if let Some(left) = ...` 只在查到值時執行大括號裡的步驟，`left` 是借來的索引。相減前用 `i64`，即使目標和重量一正一負也放得下。

```rust
use std::collections::HashMap;

fn find_pair(weights: &[i32], target: i32) -> Option<(usize, usize)> {
    let mut seen = HashMap::new();
    for (right, weight) in weights.iter().enumerate() {
        let weight = i64::from(*weight);
        let needed = i64::from(target) - weight;
        if let Some(left) = seen.get(&needed) {
            return Some((*left, right));
        }
        seen.entry(weight).or_insert(right);
    }
    None
}

fn main() {
    assert_eq!(find_pair(&[2, 3, 3, 6], 9), Some((1, 3)));
    println!("{:?}", find_pair(&[2, 3, 7, 8], 10));
}
```

要提交給網站，可以沿用第 21 課的 `answer_positions` 轉換。

每件裝備最多走訪一次，查表和記錄平均每筆花固定工作量，整趟預期時間 `O(n)`。全是不同重量且沒湊到時，暫存表會長到 `n` 格，額外空間 `O(n)`。

---

## 同一張表也能累計材料

卡比巴拉記下每次拾取的材料。沿用第 18 課的 `entry`，鍵換成材料名字，值換成數量。每拿到一把湯邊草，就從表裡借到那一格再加一。光用 `get` 只會借來看。

```rust
use std::collections::HashMap;

fn main() {
    let found = ["湯邊草", "暖泉石", "湯邊草", "湯邊草"];
    let mut counts = HashMap::new();
    for material in found {
        let count = counts.entry(material).or_insert(0);
        *count += 1;
    }
    assert_eq!(counts.get("湯邊草"), Some(&3));
    println!("{:?}", counts.get("暖泉石"));
}
```

如果有 `n` 筆材料、其中 `d` 種不同的名字，在每個名字長度有限的情況下，累計的預期時間是 `O(n)`，表留 `d` 個值，用 `O(d)` 額外空間。試著把名字換成第 11 課走訪文字得到的字元。[LeetCode 242 · Valid Anagram](https://leetcode.com/problems/valid-anagram/) 要檢查兩段文字是否由相同字元與次數組成，順序可以不同。[LeetCode 217 · Contains Duplicate](https://leetcode.com/problems/contains-duplicate/) 只問有無重複，試用第 18 課的 `HashSet`，碰到看過的值就停。

---

## 自己試試

完成渡船的 `find_pair`。先查再記，記下每種重量最早的位置。回傳最早能配對的右位置及其最早左搭檔，照 `(左, 右)` 的順序交回。用 `i64` 做相減。按 **Ctrl+R** 核對單件、同重、無解和多組候選。

```exercise
use std::collections::HashMap;

fn find_pair(weights: &[i32], target: i32) -> Option<(usize, usize)> {
    todo!()
}
```

```check
fn main() {
    assert_eq!(find_pair(&[], 8), None);
    assert_eq!(find_pair(&[4], 8), None);
    assert_eq!(find_pair(&[4, 4], 8), Some((0, 1)));
    assert_eq!(find_pair(&[5, 4, 2], 12), None);
    assert_eq!(find_pair(&[2, 3, 7, 8], 10), Some((1, 2)));
    assert_eq!(find_pair(&[2, 3, 3, 6], 9), Some((1, 3)));
    assert_eq!(find_pair(&[i32::MIN, 1, i32::MAX], i32::MAX - 1), None);
}
```

```solution
use std::collections::HashMap;

fn find_pair(weights: &[i32], target: i32) -> Option<(usize, usize)> {
    let mut seen = HashMap::new();
    for (right, weight) in weights.iter().enumerate() {
        let weight = i64::from(*weight);
        let needed = i64::from(target) - weight;
        if let Some(left) = seen.get(&needed) {
            return Some((*left, right));
        }
        seen.entry(weight).or_insert(right);
    }
    None
}
```
