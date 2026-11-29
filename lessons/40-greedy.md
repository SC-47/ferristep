## 卡比巴拉能跳到最後一塊石頭嗎

每塊跳台標著能往前跳的最遠距離。站在標 2 的台上，可以往前跳一格或兩格。標 0 的台不能再往前跳。卡比巴拉從第一塊出發，只想知道最後一塊能不能到。

跳台題把跳台換成數字清單，要判斷能否從第一格抵達末格。先試清單 `[2, 3, 0, 1, 0]`。[LeetCode 55 · Jump Game](https://leetcode.com/problems/jump-game/)

> ⚠️ 直覺陷阱
>
> 第一跳直接跳最遠會落在索引 2，後面跳不動。若先跳到索引 1，就能直接跳到索引 4。每一步看起來省力，整條路卻可能走不通。

只保留足以解題的一個選擇，並能說明捨掉其他選項為什麼仍然安全，這類做法叫**貪婪**。這題要保留的是目前可達的最遠位置，程式無須挑定下一次要在哪裡落地。

---

## 掃過每個可到的跳台

用 `farthest` 記目前能到的最遠索引，從 0 開始。往前掃時，只有掃到的索引在可達範圍內，才能把這座台的跳躍距離算進去。

| 掃到 | 可各自跳到哪裡 | 更新後可達範圍 |
| --- | --- | --- |
| 0 | 1、2 | 0 到 2 |
| 1 | 2、3、4 | 0 到 4 |
| 終點 4 已可達 | 可以停止 | 0 到 4 |

為什麼只存最遠處就夠？從一個可達位置可以跳 1 格，也可以跳任何更長但沒超出上限的距離。因此新跳得到的位置是一整段，和原本範圍接得上，中間沒有缺口。若下一個索引已在範圍之外，後面那些沒到過的台也不能幫忙延伸。

---

## 遇到範圍外就停下

遊戲若沒有跳台，就沒有終點可到，回傳 `false`。算能延伸多少格之前，用 `jump.min(last - index)` 順便把跳躍上限限制在終點，索引相加就不會超過終點。

```rust
fn can_reach_end(jumps: &[usize]) -> bool {
    if jumps.is_empty() {
        return false;
    }
    let last = jumps.len() - 1;
    let mut farthest = 0;

    for (index, &jump) in jumps.iter().enumerate() {
        if index > farthest {
            return false;
        }

        let reaches = index + jump.min(last - index);
        farthest = farthest.max(reaches);
        if farthest == last {
            return true;
        }
    }
    false
}

fn main() {
    assert!(can_reach_end(&[2, 3, 0, 1, 0]));
    assert!(!can_reach_end(&[1, 0, 2, 1]));
    println!("試過可達的跳台後，終點能到");
}
```

有 `n` 塊跳台時，每塊最多讀一次，時間是 `O(n)`。只記終點、當前索引、這一格的距離和目前最遠位置，即使跳台變多，也只用固定的額外空間 `O(1)`。

---

## 自己試試

完成 `can_reach_end`。每格數字是可以向前跳的最大格數。空清單回傳 `false`。按 **Ctrl+R** 核對一開始就在終點、能跨過零、被零截斷和第一步跳最遠會失敗的情況。

```exercise
fn can_reach_end(jumps: &[usize]) -> bool {
    todo!()
}
```

```check
fn main() {
    assert_eq!(can_reach_end(&[]), false);
    assert_eq!(can_reach_end(&[0]), true);
    assert_eq!(can_reach_end(&[2, 0, 0]), true);
    assert_eq!(can_reach_end(&[2, 3, 0, 1, 0]), true);
    assert_eq!(can_reach_end(&[1, 0, 4, 0]), false);
    assert_eq!(can_reach_end(&[0, 1]), false);
    assert_eq!(can_reach_end(&[1, usize::MAX, 0]), true);
}
```

```solution
fn can_reach_end(jumps: &[usize]) -> bool {
    if jumps.is_empty() {
        return false;
    }
    let last = jumps.len() - 1;
    let mut farthest = 0;

    for (index, &jump) in jumps.iter().enumerate() {
        if index > farthest {
            return false;
        }

        let reaches = index + jump.min(last - index);
        farthest = farthest.max(reaches);
        if farthest == last {
            return true;
        }
    }
    false
}
```
