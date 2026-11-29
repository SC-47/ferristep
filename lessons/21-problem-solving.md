## 先把背包規則說清楚

卡比巴拉要帶兩件裝備通過你遊戲裡的秤重門。橘之鏢重 2，溫泉毛巾披風重 5，浮湯草環重 3。門要求總重正好是 7。你可以先用手找出兩件，再把找法交給程式。

1. **重述。** 給我依原順序排好的重量和目標。我交回兩件不同裝備的索引。沒湊到就交回 `None`。不同件可以同重。
2. **列例子。** 先寫好期望結果，等程式完成才有答案可核對。

| 重量 | 目標 | 期望 |
| --- | --- | --- |
| `[2, 5, 3]` | 7 | `Some((0, 1))` |
| `[]` | 7 | `None` |
| `[4]` | 8 | `None` |
| `[4, 4]` | 8 | `Some((0, 1))` |
| `[2, 5]` | 6 | `None` |

3. **先用最直接的方法。** 逐一試候選組合，這種做法叫**暴力解**。選索引 `left` 後，只試它右邊的 `right`，就能避開同一件用兩次，也省去把同一對反過來再試。
4. **找可以省的工作。** 拿到一件重 5 的披風，目標是 7，你需要的另一件只能重 2。若記得先前看過的重量，就有機會省掉逐對比較。下一課會實作這個想法。
5. **跑測試。** 把步驟寫成函式，讓第 06 課的 `assert_eq!` 把實際回傳和第二步的預期一起核對。縮短例子、改進方法後，都可以再跑一次。

---

## 從比較次數讀懂 Big-O

把裝備筆數叫作 `n`。掃清單時數走訪了幾件，逐對查時數檢查了幾組總重。在最費工的情況下，例如無解，第一件可以配右邊的 `n - 1` 件，第二件剩 `n - 2` 件，最後加到 1。每對只查一次，所以總數是 `n × (n - 1) ÷ 2`。

| 裝備數 n | 掃一遍 | 前後各掃一遍 | 查所有配對 |
| --- | --- | --- | --- |
| 4 | 4 | 8 | 6 |
| 8 | 8 | 16 | 28 |
| 16 | 16 | 32 | 120 |

**Big-O** 用來說明資料越多時，成本最多按什麼速度長大。像這裡，我們用最費工的情形估計，保留長得最快的部分，略去固定倍率和影響較小的項。掃一次是 `O(n)`，先掃一次再掃一次是 `O(n)`。逐對查是 `O(n²)`，資料加倍，配對數約變四倍。只讀第一格一次，工作量有固定上限，記作 `O(1)`。

同樣可以數**額外空間**，也就是做事時另外需要多少暫存空間。逐對比較只留兩個位置和正在算的數字，裝備再多也只需固定幾格，是 `O(1)` 額外空間。這裡把原始清單和回傳的答案另計。

> ⚠️ 直覺陷阱
>
> 看到兩個迴圈，先看第二個迴圈何時執行。前後掃是 4 + 4，逐對比較則是 3 + 2 + 1。Big-O 說的是資料長大後的步數趨勢。不同電腦執行相同步驟可以花不同秒數。

---

## 逐對比較找出原始索引

[LeetCode 1 · Two Sum](https://leetcode.com/problems/two-sum/) 也問哪兩格的整數湊得出目標，交回答案的兩個原始索引。網站每次給的資料恰有一組，答案用 `Vec<i32>` 交回，順序可互換。遊戲版要容許找不到，先回傳 `Option<(usize, usize)>`。括號中的兩個位置合在同一個值裡。相加先用 `i64::from` 把 `i32` 轉成較寬的整數，兩個 `i32` 相加就放得下。

用 `[2, 5, 3, 4]` 找 9。固定 `left`，把 `right` 試到尾端，才換下一個 `left`。

| left | right | 重量和 | 下一步 |
| --- | --- | --- | --- |
| 0 | 1 | 7 | 繼續往右 |
| 0 | 2 | 5 | 繼續往右 |
| 0 | 3 | 6 | 換左邊 |
| 1 | 2 | 8 | 繼續往右 |
| 1 | 3 | 9 | 交回 `(1, 3)` |

寫成網站格式時，可用 `i32::try_from` 把索引轉成 `i32`。它交回第 16 課的 `Result`，放得下是 `Ok`，放不下是 `Err`。下方用 `.ok()` 把兩種結果變成 `Some` 和 `None`。在回傳 `Option` 的函式裡，`?` 遇到 `None` 會提早交回 `None`。用 `and_then` 把兩步接起來，只在找到配對時呼叫 `answer_positions`。找不到或轉換失敗時，這個獨立範例回傳空清單。用 `usize::MAX`（這個型別能放的最大值）核對轉換失敗。

```rust
fn find_pair(weights: &[i32], target: i32) -> Option<(usize, usize)> {
    for left in 0..weights.len() {
        for right in left + 1..weights.len() {
            let sum = i64::from(weights[left]) + i64::from(weights[right]);
            if sum == i64::from(target) {
                return Some((left, right));
            }
        }
    }
    None
}

fn answer_positions(pair: (usize, usize)) -> Option<Vec<i32>> {
    let (left, right) = pair;
    Some(vec![i32::try_from(left).ok()?, i32::try_from(right).ok()?])
}

struct Solution;

impl Solution {
    pub fn two_sum(nums: Vec<i32>, target: i32) -> Vec<i32> {
        match find_pair(&nums, target).and_then(answer_positions) {
            Some(positions) => positions,
            None => vec![],
        }
    }
}

fn main() {
    assert_eq!(Solution::two_sum(vec![2, 5, 3, 4], 9), vec![1, 3]);
    assert_eq!(find_pair(&[4, 4], 8), Some((0, 1)));
    assert_eq!(find_pair(&[4], 8), None);
    assert_eq!(answer_positions((0, usize::MAX)), None);
    println!("配對與索引轉換通過");
}
```

最壞時間仍是 `O(n²)`。兩個位置和暫存數字都有固定上限，額外空間是 `O(1)`。

---

## 自己試試

完成秤重門的 `find_pair`。先寫下一組有兩件同重裝備的例子，再用兩個迴圈逐對比。先按左索引從小到大試，同一左索引下也按右索引從小到大試。回傳第一組合格索引。記得將重量轉成 `i64` 再加。按 **Ctrl+R** 核對有解、無解和最小清單。

```exercise
fn find_pair(weights: &[i32], target: i32) -> Option<(usize, usize)> {
    todo!()
}
```

```check
fn main() {
    assert_eq!(find_pair(&[], 8), None);
    assert_eq!(find_pair(&[4], 8), None);
    assert_eq!(find_pair(&[4, 4], 8), Some((0, 1)));
    assert_eq!(find_pair(&[2, 5, 3, 4], 9), Some((1, 3)));
    assert_eq!(find_pair(&[6, 2], 7), None);
    assert_eq!(find_pair(&[2, 3, 2, 3], 5), Some((0, 1)));
    assert_eq!(find_pair(&[i32::MAX, 1, 0], 1), Some((1, 2)));
}
```

```solution
fn find_pair(weights: &[i32], target: i32) -> Option<(usize, usize)> {
    for left in 0..weights.len() {
        for right in left + 1..weights.len() {
            let sum = i64::from(weights[left]) + i64::from(weights[right]);
            if sum == i64::from(target) {
                return Some((left, right));
            }
        }
    }
    None
}
```

用第 05、06 課的迴圈和斷言，再試著替 [LeetCode 217 · Contains Duplicate](https://leetcode.com/problems/contains-duplicate/) 列三組例子。這次只問有沒有兩格的值相同。先逐對比較，下一課再改寫成只掃一次。
