## 把一個小答案用好幾次

卡比巴拉練習跳溫泉石階，一跳可以跨一階或兩階。要數到第 4 階的跳法，先看最後一跳。它從第 3 階或第 2 階起跳。只要知道到這兩階的跳法各有幾種，就能相加得到答案。站在第 0 階有一種方式，也就是一步都還沒跳。

跳階題問到指定階數有幾種跳法。用 `ways[i]` 記到第 `i` 階的跳法數，先填最小的答案，再依序往後填。[LeetCode 70 · Climbing Stairs](https://leetcode.com/problems/climbing-stairs/)

| 階數 | 怎麼算 | 跳法數 |
| --- | --- | --- |
| 0 | 留在原地 | 1 |
| 1 | 從 0 跳一階 | 1 |
| 2 | 從 1 或 0 跳 | 2 |
| 3 | 用第 2、1 階的答案 | 3 |
| 4 | 用第 3、2 階的答案 | 5 |

第 2 階的答案被用了兩次。把反覆會用的小答案存下來，再拿來解較大的問題，叫**動態規劃（DP）**。先說清楚每格代表什麼，接著決定起始值和填表順序。這張表只用階數一個索引，所以是**一維**。算 `n` 階時，每階只做固定幾次操作，時間和表格空間都隨 `n` 線性成長，也就是 `O(n)`。

---

## 湊到強化重量，材料越少越好

卡比巴拉想替溫泉毛巾披風加一層防護。鐵匠有草絮、橘皮、湯石三種強化材料，重量是 1、3、4，每種都可以重複拿。要正好湊到重量 6，想知道最少要幾份。換成硬幣的面額與目標金額，就是問最少要幾枚硬幣。湊不到時硬幣題交回 `-1`，遊戲用 `None` 表示。[LeetCode 322 · Coin Change](https://leetcode.com/problems/coin-change/)

令 `best[w]` 代表湊到重量 `w` 的最少份數。重量 0 只需 0 份，記成 `Some(0)`。假如最後一份重 3，前面的材料得湊成 `w - 3`。若那一格有答案，拿它加 1 就得到一個候選。把所有放得下的材料都試成最後一份，再留最小值。材料重量都大於 0，所以依重量從小到大填時，需要的格子已經算好。

| 重量 | 最後拿 1 | 最後拿 3 | 最後拿 4 | 最少份數 |
| --- | --- | --- | --- | --- |
| 0 | — | — | — | 0 |
| 1 | 1 | — | — | 1 |
| 2 | 2 | — | — | 2 |
| 3 | 3 | 1 | — | 1 |
| 4 | 2 | 2 | 1 | 1 |
| 5 | 2 | 3 | 2 | 2 |
| 6 | 3 | 2 | 3 | 2 |

> ⚠️ 直覺陷阱
>
> 先拿最重的 4，剩下只能拿 1 和 1，共三份。用兩份 3 更省。重量 0 可以用 0 份湊出來。若只有重 3 的材料，重量 1 才是湊不到，表裡應放 `None`。

---

## 用較小的重量填下一格

`None` 的格子無法提供候選。舊答案如果有值，`old.min(candidate)` 會回傳兩個數字中較小的一個。

```rust
fn fewest_materials(weights: &[usize], target: usize) -> Option<usize> {
    let mut best: Vec<Option<usize>> = vec![None; target + 1];
    best[0] = Some(0);

    for total in 1..=target {
        for &weight in weights {
            if weight > total {
                continue;
            }
            if let Some(previous) = best[total - weight] {
                let candidate = previous + 1;
                best[total] = Some(match best[total] {
                    Some(old) => old.min(candidate),
                    None => candidate,
                });
            }
        }
    }
    best[target]
}

fn main() {
    assert_eq!(fewest_materials(&[1, 3, 4], 6), Some(2));
    assert_eq!(fewest_materials(&[3], 1), None);
    assert_eq!(fewest_materials(&[3], 0), Some(0));
    println!("兩份橘皮正好湊成重量 6");
}
```

目標重量為 `W`、有 `k` 種材料時，先準備 `W + 1` 格，再為每個正重量試至多 `k` 種材料，時間是 `O(1 + W + Wk)`。只需要這張表，額外空間是 `O(W + 1)`。目標重量加倍時，即使材料種類不變，要填的格子也幾乎加倍。

---

## 自己試試

完成 `fewest_materials`。每種材料重量都是正整數，可以拿任意多份。回傳正好湊成 `target` 的最少份數。無法湊出時回傳 `None`。按 **Ctrl+R** 核對目標為零、無材料、湊不到和最大材料反而多用一份的情況。

```exercise
fn fewest_materials(weights: &[usize], target: usize) -> Option<usize> {
    todo!()
}
```

```check
fn main() {
    assert_eq!(fewest_materials(&[], 0), Some(0));
    assert_eq!(fewest_materials(&[], 7), None);
    assert_eq!(fewest_materials(&[2, 4], 7), None);
    assert_eq!(fewest_materials(&[4, 3, 1], 6), Some(2));
    assert_eq!(fewest_materials(&[2, 4, 2], 6), Some(2));
    assert_eq!(fewest_materials(&[7, 5], 5), Some(1));
    assert_eq!(fewest_materials(&[7, 5], 3), None);
}
```

```solution
fn fewest_materials(weights: &[usize], target: usize) -> Option<usize> {
    let mut best: Vec<Option<usize>> = vec![None; target + 1];
    best[0] = Some(0);

    for total in 1..=target {
        for &weight in weights {
            if weight > total {
                continue;
            }
            if let Some(previous) = best[total - weight] {
                let candidate = previous + 1;
                best[total] = Some(match best[total] {
                    Some(old) => old.min(candidate),
                    None => candidate,
                });
            }
        }
    }
    best[target]
}
```
