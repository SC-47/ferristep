## 把三個效果開關放進一個數字

卡比巴拉的關卡有三個設定：磁力、光線吸引、復活點。每項都能獨立開關。用三個布林值就能做到，也可以把它們存進一個無號整數。像十進位每格可以填 0 到 9，**二進位**每格只填 0 或 1。這樣的一格叫一個**位元**，從右邊起編號 0。用 `0b` 開頭可直接寫二進位數字，例如 `0b101` 是十進位的 5，也就是 4 + 1。

| 效果 | 位元編號 | 單獨開啟時 |
| --- | --- | --- |
| 磁力 | 0 | 001 |
| 光線吸引 | 1 | 010 |
| 復活點 | 2 | 100 |

`1_u32 << bit` 把只有最右邊一格為 1 的數字往左移 `bit` 格，叫**左移**。`u32` 有 32 格，所以這裡的有效位元編號是 0 到 31。這個為了操作特定位元而做出的數字叫**遮罩**。

兩個數字做位元運算時，每一格各自計算：

- AND（`&`）要兩邊都是 1 才得到 1。用 `flags & mask` 只留下指定的一格，結果不等於 0 就表示開著。
- OR（`|`）只要有一邊是 1 就得到 1。用 `flags | mask` 把指定的一格打開。
- NOT（`!`）把每格的 0、1 對調。用 `flags & !mask` 關掉指定的一格，別格和 1 做 AND 便會保留原值。
- XOR（`^`）兩邊不同才得到 1。用 `flags ^ mask` 翻轉指定的一格。

---

## 三個開關逐一改

表中只列右邊三格。從只有光線吸引開著的設定開始。

| 動作 | 位元算式 | 結果 |
| --- | --- | --- |
| 開磁力 | `010 OR 001` | 011 |
| 再開一次磁力 | `011 OR 001` | 011 |
| 查復活點 | `011 AND 100` | 000，關著 |
| 關光線吸引 | `011 AND 101` | 001 |
| 翻轉復活點 | `001 XOR 100` | 101 |
| 再翻轉復活點 | `101 XOR 100` | 001 |

> ⚠️ 直覺陷阱
>
> OR 逐格運算，開同一格兩次仍是 1，不會像加法進位。XOR 則會把同一格翻兩次，回到原來的狀態。選單上明確的「開啟」按鈕該用 OR。

---

## 用 XOR 找沒配成對的一筆

遊戲把每個效果的啟用和解除各記一次，兩筆使用同一個編號。若只有一個效果缺少解除紀錄，可以找出那個只出現一次的編號。找落單數字的題目也只有一筆沒配對，其餘數字都各出現兩次。[LeetCode 136 · Single Number](https://leetcode.com/problems/single-number/)

從 0 開始，沿清單做 XOR。相同數字對同一組位元翻兩次，位置隔得再遠，效果也會抵銷。最後只留下沒配成對的編號。

| 讀到的編號 | 累積值（二進位） | 累積值（十進位） |
| --- | --- | --- |
| 尚未讀 | 000 | 0 |
| 3 | 011 | 3 |
| 5 | 110 | 6 |
| 2 | 100 | 4 |
| 3 | 111 | 7 |
| 5 | 010 | 2 |

```rust
fn is_on(flags: u32, bit: u32) -> bool {
    let mask = 1_u32 << bit;
    (flags & mask) != 0
}

fn enable(flags: u32, bit: u32) -> u32 {
    let mask = 1_u32 << bit;
    flags | mask
}

fn disable(flags: u32, bit: u32) -> u32 {
    let mask = 1_u32 << bit;
    flags & !mask
}

fn unpaired(log: &[u32]) -> u32 {
    let mut answer = 0;
    for &id in log {
        answer = answer ^ id;
    }
    answer
}

fn main() {
    let lights = 0b010;
    let flags = enable(lights, 0);
    assert_eq!(enable(flags, 0), 0b011);
    assert!(!is_on(flags, 2));
    let flags = disable(flags, 1);
    assert_eq!(flags, 0b001);
    let toggled = flags ^ (1_u32 << 2);
    assert_eq!(toggled, 0b101);
    assert_eq!(toggled ^ (1_u32 << 2), flags);
    assert_eq!(unpaired(&[3, 5, 2, 3, 5]), 2);
    println!("開關與解除紀錄核對通過");
}
```

每次查、開或關一個開關，做固定幾次 `u32` 運算，所以時間和額外空間都是 `O(1)`。有 `n` 筆效果紀錄時，找落單編號要掃 `n` 筆，只保存一個累積值，時間 `O(n)`、額外空間 `O(1)`。

---

## 自己試試

完成 `is_on`、`enable` 和 `disable`，分別查詢、開啟和關閉一個位元。所有的 `bit` 都在 0 到 31 之間。`enable` 和 `disable` 回傳新的設定值。按 **Ctrl+R** 核對重複開啟、重複關閉、其他位元維持原值和最高的位元。

```exercise
fn is_on(flags: u32, bit: u32) -> bool {
    todo!()
}

fn enable(flags: u32, bit: u32) -> u32 {
    todo!()
}

fn disable(flags: u32, bit: u32) -> u32 {
    todo!()
}
```

```check
fn main() {
    assert_eq!(is_on(0, 0), false);
    assert_eq!(is_on(0b101, 2), true);
    assert_eq!(is_on(0b101, 1), false);
    assert_eq!(enable(0b010, 0), 0b011);
    assert_eq!(enable(0b011, 0), 0b011);
    assert_eq!(disable(0b111, 1), 0b101);
    assert_eq!(disable(0b101, 1), 0b101);
    let high = enable(0b101, 31);
    assert_eq!(high, 0x8000_0005);
    assert_eq!(is_on(high, 31), true);
    assert_eq!(disable(high, 31), 0b101);
}
```

```solution
fn is_on(flags: u32, bit: u32) -> bool {
    let mask = 1_u32 << bit;
    (flags & mask) != 0
}

fn enable(flags: u32, bit: u32) -> u32 {
    let mask = 1_u32 << bit;
    flags | mask
}

fn disable(flags: u32, bit: u32) -> u32 {
    let mask = 1_u32 << bit;
    flags & !mask
}
```

---

## 專案｜技能樹與關卡規劃器

卡比巴拉出發前要知道三件事：技能能否按前置排出順序、到復活點最少花多久、能帶多少防禦過窄橋。三個結果各自計算。有循環的技能樹仍可檢查路線，走不到復活點時也能先算裝備。

把第 35 課的 `skill_order`、第 37 課的 `travel_times` 和第 39 課的 `best_defense` 放在下方同一份程式裡，可回各課找「自己試試」的解法。呼叫這三個函式，將結果放進 `Plan` 對應的欄位。時間表要取 `checkpoint` 那格。用石橋的路段和窄橋的裝備資料試算，到復活點需 5 秒，負重上限 6 時最高防禦是 9。

技能和地點各有自己的編號。前置配對是 `(前置, 後續)`，單向路段是 `(起點, 終點, 秒數)`，裝備是 `(重量, 防禦)`。所有索引都有效，路段花費非負，裝備重量為正。按 **Ctrl+R** 核對合法順序、循環、較晚找到的近路、走不到和負重邊界。

```exercise
struct Plan {
    order: Option<Vec<usize>>,
    seconds: Option<u64>,
    defense: usize,
}

fn plan_level(
    skills: usize,
    needs: &[(usize, usize)],
    places: usize,
    roads: &[(usize, usize, u32)],
    start: usize,
    checkpoint: usize,
    gear: &[(usize, usize)],
    limit: usize,
) -> Plan {
    todo!()
}
```

```check
fn main() {
    let route = [(0, 2, 8), (0, 1, 2), (1, 2, 3)];
    let gear = [(5, 8), (2, 4), (3, 5)];
    let plan = plan_level(3, &[(1, 0), (0, 2)], 3, &route, 0, 2, &gear, 6);
    assert_eq!(plan.order, Some(vec![1, 0, 2]));
    assert_eq!(plan.seconds, Some(5));
    assert_eq!(plan.defense, 9);

    let plan = plan_level(2, &[(0, 1), (1, 0)], 3, &route, 0, 2, &gear, 0);
    assert_eq!(plan.order, None);
    assert_eq!(plan.seconds, Some(5));
    assert_eq!(plan.defense, 0);

    let plan = plan_level(0, &[], 3, &route, 2, 1, &gear, 4);
    assert_eq!(plan.order, Some(vec![]));
    assert_eq!(plan.seconds, None);
    assert_eq!(plan.defense, 5);

    let plan = plan_level(1, &[], 1, &[], 0, 0, &[], 0);
    assert_eq!(plan.order, Some(vec![0]));
    assert_eq!(plan.seconds, Some(0));
    assert_eq!(plan.defense, 0);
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

use std::cmp::Reverse;
use std::collections::BinaryHeap;

fn travel_times(count: usize, roads: &[(usize, usize, u32)], start: usize) -> Vec<Option<u64>> {
    let mut exits = vec![Vec::new(); count];
    for &(from, to, cost) in roads {
        exits[from].push((to, cost));
    }

    let mut best = vec![None; count];
    let mut pending = BinaryHeap::new();
    best[start] = Some(0);
    pending.push(Reverse((0, start)));

    while let Some(Reverse((time, point))) = pending.pop() {
        if best[point] != Some(time) {
            continue;
        }

        for &(to, cost) in &exits[point] {
            let arrival = time + u64::from(cost);
            if let Some(old) = best[to] {
                if old <= arrival {
                    continue;
                }
            }
            best[to] = Some(arrival);
            pending.push(Reverse((arrival, to)));
        }
    }
    best
}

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

struct Plan {
    order: Option<Vec<usize>>,
    seconds: Option<u64>,
    defense: usize,
}

fn plan_level(
    skills: usize,
    needs: &[(usize, usize)],
    places: usize,
    roads: &[(usize, usize, u32)],
    start: usize,
    checkpoint: usize,
    gear: &[(usize, usize)],
    limit: usize,
) -> Plan {
    Plan {
        order: skill_order(skills, needs),
        seconds: travel_times(places, roads, start)[checkpoint],
        defense: best_defense(gear, limit),
    }
}
```

---

## 帶得走的觀念

碰到新題，先寫出輸入、輸出和兩三個小例子，包含最小的案例和最容易猜錯的案例。問自己現在重複做了什麼、題目給了什麼規則可以少做一點，再挑做法。

| 題目有什麼線索？ | 可以先想哪種做法？ |
| --- | --- |
| 反覆問某值有沒有、出現幾次 | 用雜湊表或集合記住看過的值 |
| 要看連續一段，左右端移動時舊資料可沿用 | 滑動視窗；可從兩端排除候選時用雙指標 |
| 一路往前，最近加進來的得先處理 | 堆疊；想找下一個較大值時可讓堆疊保持一定的大小順序 |
| 資料已按順序排好，一次可排除一半 | 二分搜尋 |
| 資料接成一串、分出很多路，或共用文字開頭 | 串列逐站走、樹走訪、Trie 按字元找 |
| 隨時要取下一個最小或最大值 | 堆積 |
| 要試出所有搭配，選完一項還能撤回 | 回溯；遞迴可把後續選擇交給下一層 |
| 問哪裡走得到、走多遠、哪些事先做 | DFS 或 Flood Fill 找一區；同成本用 BFS，非負且不同成本用 Dijkstra；前置用拓撲排序 |
| 不斷新增雙向連線，只問是否同群 | 並查集 |
| 好幾種選法會用到同一個小答案 | 動態規劃，先定義每格和填表順序 |
| 能說明先選哪個就不會失去好答案 | 貪婪；處理時段還要先定端點規則與排序依據 |
| 少量開關各自獨立，或資料能成對抵銷 | 位元運算 |

這些做法、逐步走訪的順序和 Big-O 的數法都能帶到其他語言。用 Rust 寫時，再確認索引是 `usize`、整數裝不裝得下、文字在數位元組還是字元，以及目前在讀借用、修改借用還是交接節點的所有權。

從本部挑一題還沒做過的同類題。先說出題目的線索和你要保存的資料，手算一個普通案例與一個邊界案例，再寫程式。最後用一句話說資料多一倍時，時間和額外空間大約怎麼變。
