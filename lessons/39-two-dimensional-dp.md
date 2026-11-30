## 在負重上限內挑防禦最高的裝備

卡比巴拉要穿過窄橋，能帶的裝備總重最多是 6。溫泉毛巾披風重 5、防禦 8，浮湯草環重 2、防禦 4，冰湯帽重 3、防禦 5。每件裝備只有一件，可以拿，也可以留在岸上。

上一課只用目標重量查表，因為任何一格都能再拿同一種材料。這次每件裝備只能拿一次，還得記已經有幾件可以選。`best[i][c]` 代表從清單**前 `i` 件**挑，總重不超過容量 `c` 時的最高防禦。列看件數，欄看容量，要用兩個索引，所以是**二維動態規劃**。

平分題問能否把一組正整數分成兩堆，讓兩堆的總和相同。總和是奇數就無法平分。總和是偶數時，把每個數字都同時當作重量和分數，容量設成總和的一半。如果最高分正好到達容量，選出的總重就是一半，留下的另一堆也同重。[LeetCode 416 · Partition Equal Subset Sum](https://leetcode.com/problems/partition-equal-subset-sum/)

---

## 拿與不拿都往上一列找

沒有裝備可選時，防禦都是 0。每加進一件可選的裝備，就用上一列算新的一列。

- 不拿這件，照抄上一列同容量的防禦。
- 放得下就也試拿。先扣掉這件的重量，用剩餘容量查上一列，再把這件的防禦加回。
- 兩個結果取較大的值。

| 可選裝備 | 上限 0 | 上限 1 | 上限 2 | 上限 3 | 上限 4 | 上限 5 | 上限 6 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 無 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 加毛巾披風（5，8） | 0 | 0 | 0 | 0 | 0 | 8 | 8 |
| 加浮湯草環（2，4） | 0 | 0 | 4 | 4 | 4 | 8 | 8 |
| 加冰湯帽（3，5） | 0 | 0 | 4 | 5 | 5 | 9 | 9 |

最後一格若不拿冰湯帽，照抄上一列容量 6 的 8。若拿冰湯帽，剩容量 3，上一列有防禦 4，加上冰湯帽的 5 得到 9。浮湯草環和冰湯帽合重 5，留一格空著仍然最強。

> ⚠️ 直覺陷阱
>
> 算浮湯草環那一列的容量 4 時，若拿浮湯草環後再讀同一列的容量 2，就會把同一件浮湯草環算兩次。每次讀上一列，因為它只看這件之前的裝備。

---

## 每一列添一件候選裝備

清單用 `(重量, 防禦)` 表示每件裝備。表有「件數加一」列，因為前 0 件也有一列。`gear[i - 1]` 才是前 `i` 件裡最新加入考慮的一件。

```rust
fn best_defense(gear: &[(usize, usize)], limit: usize) -> usize {
    let mut best = vec![vec![0; limit + 1]; gear.len() + 1];
    for i in 1..=gear.len() {
        let (weight, defense) = gear[i - 1];
        for capacity in 0..=limit {
            let skip = best[i - 1][capacity];
            best[i][capacity] = if weight <= capacity {
                let take = defense + best[i - 1][capacity - weight];
                skip.max(take)
            } else {
                skip
            };
        }
    }
    best[gear.len()][limit]
}

fn main() {
    let gear = [(5, 8), (2, 4), (3, 5)];
    assert_eq!(best_defense(&gear, 6), 9);

    // 把 2、3、5 平分。總和是 10，容量設成 5。
    let weights_as_scores = [(2, 2), (3, 3), (5, 5)];
    assert_eq!(best_defense(&weights_as_scores, 5), 5);
    println!("浮湯草環和冰湯帽共重 5，防禦是 9");
}
```

`n` 件裝備、負重上限 `W`，一共要建 `(n + 1) × (W + 1)` 格，每格只做固定幾次讀寫。時間和額外空間都是 `O((n + 1)(W + 1))`。如果只要最後的分數，算完新的一列就可以丟掉更早的列，只留相鄰兩列。

---

## 兩個索引也可以各數一段文字

想找兩段文字中能照原順序一起留下的字。可以略過字元，所以保留的字不必連在一起。這種保留結果叫**子序列**。題目要回傳兩段文字共有的最長子序列長度。[LeetCode 1143 · Longest Common Subsequence](https://leetcode.com/problems/longest-common-subsequence/)

列數改成第一段文字取開頭幾個字，欄數改成第二段文字取開頭幾個字。任一段取 0 個字時，共有長度是 0。若兩邊最後的字相同，可把它接在左上格的答案後面，長度加 1。若不同，略過第一段或第二段最後一個字，比較上格和左格。

| 開頭取到 | 空 | 草 | 草帽 |
| --- | --- | --- | --- |
| 空 | 0 | 0 | 0 |
| 湯 | 0 | 0 | 0 |
| 湯帽 | 0 | 0 | 1 |

「湯帽」和「草帽」都能留下「帽」。這張表的兩個索引都是文字長度，裝備表的兩個索引則分別是件數和容量。先用一句話定義每格，就能判斷該讀哪些小答案。

---

## 自己試試

完成 `best_defense`。每件裝備重量為正整數、防禦為非負整數。即使數值相同，只要是清單裡不同的兩筆，就能各拿一次。回傳負重上限內能得到的最高防禦。按 **Ctrl+R** 核對零容量、同重的不同件、只能拿一次和最強組合沒裝滿的情況。

```exercise
fn best_defense(gear: &[(usize, usize)], limit: usize) -> usize {
    todo!()
}
```

```check
fn main() {
    assert_eq!(best_defense(&[], 8), 0);
    assert_eq!(best_defense(&[(1, 9)], 0), 0);
    assert_eq!(best_defense(&[(2, 4), (2, 4), (4, 7)], 4), 8);
    assert_eq!(best_defense(&[(2, 4)], 4), 4);
    assert_eq!(best_defense(&[(5, 8), (2, 4), (3, 5)], 6), 9);
    assert_eq!(best_defense(&[(5, 20), (1, 0)], 4), 0);
}
```

```solution
fn best_defense(gear: &[(usize, usize)], limit: usize) -> usize {
    let mut best = vec![vec![0; limit + 1]; gear.len() + 1];
    for i in 1..=gear.len() {
        let (weight, defense) = gear[i - 1];
        for capacity in 0..=limit {
            let skip = best[i - 1][capacity];
            best[i][capacity] = if weight <= capacity {
                let take = defense + best[i - 1][capacity - weight];
                skip.max(take)
            } else {
                skip
            };
        }
    }
    best[gear.len()][limit]
}
```
