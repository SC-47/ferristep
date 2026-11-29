## 哪天才遇到更高收盤價？

卡比巴拉替溫泉商店做了一張股價紀錄。每一天都要填「往後幾天才第一次看到更高的收盤價」，看不到就填 0。用第 21 課的做法，可以每一天都往右重找。這次換個方向想：每讀到一天新價格，看看它能替哪些還在等的日子填答案。

用第 25 課的堆疊記下等待中的**日子索引**。新價格只要比堆疊尾端那天高，就取出那天，把兩天的索引相減，接著再檢查下一個尾端。等尾端價格大於或等於今天，就把今天放進去。因為尾端是剩下等待日裡最低的價位，連它都等不到更高價，底下的日子也等不到。

這樣一來，從堆疊底部走到尾端，價格只會降或持平。用堆疊維持一種大小順序，就叫**單調堆疊**。

> ⚠️ 直覺陷阱
>
> 今天和尾端同價，兩天都還要等。若用「大於或等於」當取出條件，就會在第一次遇到同價時填錯答案。

---

## 一天可以結束好幾筆等待

[LeetCode 739 · Daily Temperatures](https://leetcode.com/problems/daily-temperatures/) 把股價換成每日氣溫，每天要回報隔多久才會第一次變得更暖，之後沒有更暖的一天就保留 0。

用股價 `[8, 5, 5, 6, 9, 7]` 走一次。儲存位置，才能在找到答案時算出相隔幾天。表內堆疊尾端在右。

| 日索引 | 收盤價 | 這次填的天數 | 等待中的日索引 |
| --- | --- | --- | --- |
| 0 | 8 | — | 0 |
| 1 | 5 | — | 0、1 |
| 2 | 5 | — | 0、1、2 |
| 3 | 6 | 第 2 日等 1，第 1 日等 2 | 0、3 |
| 4 | 9 | 第 3 日等 1，第 0 日等 4 | 4 |
| 5 | 7 | — | 4、5 |

填好天數就取出那天。之後即使再創新高，也不會改寫第一次等到更高價的天數。走完時，索引 4 和 5 還在等，它們的答案都是 0。

---

## 用堆疊尾端逐筆解除等待

`last()` 從尾端借看一筆，空堆疊回傳 `None`。和第 22 課的 `if let` 一樣，`while let Some(...)` 只在有值時走進大括號，每輪都會再取一次尾端。`Some(&earlier)` 把借來的索引複製成可直接使用的數字。可以先用 `vec![0; prices.len()]` 建好每格都是 0 的答案清單，以後只改算出答案的格子。

```rust
fn days_until_higher(prices: &[i32]) -> Vec<usize> {
    let mut waits = vec![0; prices.len()];
    let mut pending: Vec<usize> = Vec::new();
    for today in 0..prices.len() {
        while let Some(&earlier) = pending.last() {
            if prices[today] <= prices[earlier] {
                break;
            }
            pending.pop();
            waits[earlier] = today - earlier;
        }
        pending.push(today);
    }
    waits
}

fn main() {
    let waits = days_until_higher(&[8, 5, 5, 6, 9, 7]);
    assert_eq!(waits, vec![4, 2, 1, 1, 0, 0]);
    println!("{waits:?}");
}
```

每筆日子最多放入一次、取出一次；每個新日子頂多再做一次因價位不夠而停下的比較。就算有內外兩層迴圈，總時間也是 `O(n)`。如果價格一路下降，堆疊會放滿 `n` 天，答案另計的額外空間是 `O(n)`。交給網站時，等待天數可用第 21 課的方法轉成題目要求的 `i32`。

---

## 自己試試

完成 `days_until_higher`。讓堆疊存日子索引，今天價格夠高就一直從尾端解除等待。按 **Ctrl+R** 核對同價、連跌、一天解除多筆等待，以及清單很短的情形。

```exercise
fn days_until_higher(prices: &[i32]) -> Vec<usize> {
    todo!()
}
```

```check
fn main() {
    assert_eq!(days_until_higher(&[]), Vec::<usize>::new());
    assert_eq!(days_until_higher(&[4]), vec![0]);
    assert_eq!(days_until_higher(&[9, 7, 5]), vec![0, 0, 0]);
    assert_eq!(days_until_higher(&[5, 5, 5]), vec![0, 0, 0]);
    assert_eq!(days_until_higher(&[4, 4, 4, 6]), vec![3, 2, 1, 0]);
    assert_eq!(days_until_higher(&[8, 5, 5, 6, 9, 7]), vec![4, 2, 1, 1, 0, 0]);
    assert_eq!(days_until_higher(&[1, 2, 3]), vec![1, 1, 0]);
}
```

```solution
fn days_until_higher(prices: &[i32]) -> Vec<usize> {
    let mut waits = vec![0; prices.len()];
    let mut pending: Vec<usize> = Vec::new();
    for today in 0..prices.len() {
        while let Some(&earlier) = pending.last() {
            if prices[today] <= prices[earlier] {
                break;
            }
            pending.pop();
            waits[earlier] = today - earlier;
        }
        pending.push(today);
    }
    waits
}
```

延伸題 [LeetCode 84 · Largest Rectangle in Histogram](https://leetcode.com/problems/largest-rectangle-in-histogram/) 換成一排不同高度的柱子，找能跨過相鄰柱子的最大矩形。先想遇到更矮的柱子時，哪些高度不能再往右延伸。[LeetCode 42 · Trapping Rain Water](https://leetcode.com/problems/trapping-rain-water/) 問下雨後柱子之間能存多少水。先畫三根柱子，看看凹處的水面受哪兩邊限制。
