## 每一招都等前置學完

卡比巴拉先學「頂橘」，才能練「橘之鏢」和「泡湯盾」。「橘湯陣」同時需要這兩招，「摸魚」則可以隨時學。從第 20 課的技能配置出發，這次要替每一招加上前置條件，也要檢查設計會不會卡住。

用第 34 課的圖表示。每招是節點，每個條件畫一條有方向的邊，從前置招指向解鎖的招。這種邊只能順著箭頭看，整張圖叫**有向圖**。進到某招的箭頭數叫**入度**。起初還沒學任何一招，入度就是尚未滿足的前置數。

| 編號 | 技能 | 前置 | 起始未滿足數 |
| --- | --- | --- | --- |
| 0 | 頂橘 | 無 | 0 |
| 1 | 橘之鏢 | 頂橘 | 1 |
| 2 | 泡湯盾 | 頂橘 | 1 |
| 3 | 橘湯陣 | 橘之鏢、泡湯盾 | 2 |
| 4 | 摸魚 | 無 | 0 |

[LeetCode 207 · Course Schedule](https://leetcode.com/problems/course-schedule/) 問按照每門課的前置規定，能不能把課都修完。[LeetCode 210 · Course Schedule II](https://leetcode.com/problems/course-schedule-ii/) 進一步要求交回可行的修課順序。讓每條箭頭的起點都排在終點前面的做法，叫**拓撲排序**。

---

## 從可學清單逐招解鎖

未滿足數為 0 的技能先排入佇列。每取出一招，就排進學習順序，並把它指向的各招減 1。減到 0 就排入佇列。

「頂橘」解鎖「橘之鏢」和「泡湯盾」，兩者齊備才解鎖「橘湯陣」。開始可學的是「頂橘、摸魚」。下表的數字按技能編號 0 至 4 排列，顯示每一步後的未滿足數。

| 學到 | 未滿足數 | 現在可學，佇列前 → 後 |
| --- | --- | --- |
| 頂橘 | 0、0、0、2、0 | 摸魚、橘之鏢、泡湯盾 |
| 摸魚 | 0、0、0、2、0 | 橘之鏢、泡湯盾 |
| 橘之鏢 | 0、0、0、1、0 | 泡湯盾 |
| 泡湯盾 | 0、0、0、0、0 | 橘湯陣 |
| 橘湯陣 | 0、0、0、0、0 | 空 |

> ⚠️ 直覺陷阱
>
> 學完「橘之鏢」，「橘湯陣」還在等「泡湯盾」。橘之鏢和泡湯盾之間沒有前置箭頭，兩者可以對調，仍然合法。若再規定「頂橘」要先學「橘湯陣」，就形成循環。即使能先學「摸魚」，也會在另外四招卡住。

佇列空時若還有招沒排入，就沿未滿足的前置一路往回找。每招至少還卡著一個前置，招數有限，必會回到找過的某一招，形成循環。

---

## 用兩張表記箭頭與數量

用 `unlocks[before]` 記下學會 `before` 後影響哪些技能，用 `missing[after]` 記下 `after` 還等幾招。每對輸入是 `(前置, 後續)`。LeetCode 207、210 的課程配對是 `[後續, 前置]`，接到下列函式前要調換位置。這裡技能編號從 0 起，小於技能總數。

```rust
use std::collections::VecDeque;

fn skill_order(count: usize, needs: &[(usize, usize)]) -> Option<Vec<usize>> {
    let mut unlocks = vec![Vec::new(); count];
    let mut missing = vec![0_usize; count];
    for &(before, after) in needs {
        unlocks[before].push(after);
        missing[after] += 1;
    }

    let mut ready = VecDeque::new();
    for (skill, &left) in missing.iter().enumerate() {
        if left == 0 {
            ready.push_back(skill);
        }
    }

    let mut order = Vec::new();
    while let Some(skill) = ready.pop_front() {
        order.push(skill);
        for &after in &unlocks[skill] {
            missing[after] -= 1;
            if missing[after] == 0 {
                ready.push_back(after);
            }
        }
    }

    if order.len() == count {
        Some(order)
    } else {
        None
    }
}

fn main() {
    let needs = [(0, 1), (0, 2), (1, 3), (2, 3)];
    assert_eq!(skill_order(5, &needs), Some(vec![0, 4, 1, 2, 3]));
    assert_eq!(skill_order(5, &[(0, 1), (0, 2), (1, 3), (2, 3), (3, 0)]), None);
    println!("技能前置核對通過");
}
```

若只問第 207 題的「能否修完」，可看回傳值是否為 `Some`。第 210 題則要取出這個順序，遇到循環才交回空清單。此處用 `Some(vec![])` 表示零招也已排完，用 `None` 表示剩下有招排不了。

有 `V` 個技能、`E` 條前置時，先掃過每招和每條前置來建表。之後每招最多進出佇列各一次，每條箭頭最多再處理一次，時間是 `O(V + E)`。不算回傳的順序，相鄰清單、未滿足數與佇列合計要 `O(V + E)` 額外空間。

---

## 自己試試

完成 `skill_order`。輸入的每對 `(前置, 後續)` 都是有效編號。成功時交回包含所有技能的合法順序，若卡在循環就回傳 `None`。若有多種合法順序，可交回任意一種。按 **Ctrl+R** 核對多個前置、獨立分支、無技能、彼此相依和自己依賴自己的情況。

```exercise
use std::collections::VecDeque;

fn skill_order(count: usize, needs: &[(usize, usize)]) -> Option<Vec<usize>> {
    todo!()
}
```

```check
fn verify(count: usize, needs: &[(usize, usize)]) {
    let order = skill_order(count, needs).expect("應能排出順序");
    assert_eq!(order.len(), count);
    let mut position = vec![None; count];
    for (index, &skill) in order.iter().enumerate() {
        assert!(skill < count);
        assert_eq!(position[skill], None);
        position[skill] = Some(index);
    }
    for &(before, after) in needs {
        assert!(position[before].unwrap() < position[after].unwrap());
    }
}

fn main() {
    assert_eq!(skill_order(0, &[]), Some(vec![]));
    verify(1, &[]);
    verify(4, &[]);
    verify(6, &[(2, 0), (2, 3), (1, 0), (0, 4)]);
    verify(6, &[(1, 2), (0, 2), (4, 5)]);
    assert_eq!(skill_order(5, &[(0, 1), (1, 2), (2, 0), (3, 4)]), None);
    assert_eq!(skill_order(2, &[(1, 1)]), None);
}
```

```solution
use std::collections::VecDeque;

fn skill_order(count: usize, needs: &[(usize, usize)]) -> Option<Vec<usize>> {
    let mut unlocks = vec![Vec::new(); count];
    let mut missing = vec![0_usize; count];
    for &(before, after) in needs {
        unlocks[before].push(after);
        missing[after] += 1;
    }

    let mut ready = VecDeque::new();
    for (skill, &left) in missing.iter().enumerate() {
        if left == 0 {
            ready.push_back(skill);
        }
    }

    let mut order = Vec::new();
    while let Some(skill) = ready.pop_front() {
        order.push(skill);
        for &after in &unlocks[skill] {
            missing[after] -= 1;
            if missing[after] == 0 {
                ready.push_back(after);
            }
        }
    }

    if order.len() == count {
        Some(order)
    } else {
        None
    }
}
```
