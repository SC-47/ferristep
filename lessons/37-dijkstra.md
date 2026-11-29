## 步數少的路，可能走得更久

草怪要從草地走到卡比巴拉身邊。走一步沙地要 8 秒，繞石橋走兩步卻只要 5 秒。第 34 課的 **BFS** 在每一步花費相同時能找到最少步數。這次每條邊有自己的花費，我們要比較走過的邊加起來要多久。附在邊上的花費也叫**權重**。

先把每處的到達時間記成 `None`，表示還沒找到路。起點已經到了，記為 `Some(0)`。用第 32 課的最小優先堆積保存 `(時間, 地點)`，每次取出目前時間最小的一筆，再試著從該地點沿每條單向路段出發。這個方法叫 **Dijkstra**，本課的路段費用都是大於或等於零的整數。

在網路傳訊題裡，訊號可以同時沿好幾條單向連線傳送。先求每處最早收到訊號的時間，再找其中最晚的一刻，就知道所有地方何時都收到。只要有一處收不到，題目要回報 `-1`。遊戲先保留各地的結果，收不到的地方用 `None` 表示。[LeetCode 743 · Network Delay Time](https://leetcode.com/problems/network-delay-time/)

---

## 找到更省時的路就更新

從 0 出發，直走沙地 0 → 2 花 8 秒。先走石橋 0 → 1 花 2 秒，再從 1 → 2 花 3 秒。第 3 處沒有路可進。下表中的待取紀錄按取出優先順序列出。

| 取出（秒，地點） | 更新 | 還在等的紀錄 |
| --- | --- | --- |
| 尚未取出 | 起點記 0 秒 | (0, 0) |
| (0, 0) | 1 記 2 秒，2 記 8 秒 | (2, 1)、(8, 2) |
| (2, 1) | 2 改記 5 秒 | (5, 2)、(8, 2) |
| (5, 2) | 無路可再出發 | (8, 2) |
| (8, 2) | 舊紀錄，略過 | 空 |

> ⚠️ 直覺陷阱
>
> 第一次發現 2 時，只知道有一條 8 秒的路。更新成 5 秒後，堆積裡還有原來的 8 秒紀錄。取出時先跟目前的表比對，時間不同就略過。

為什麼取出最新且最小的一筆就能確定答案？如果還有一條更快的路，它從已確定的地點走到第一個未確定地點時，花費就應該比這一筆更少。因為後面的路只能再加上零或正的花費。那筆更小的時間在走過前一站時就會被放進堆積，應該更早被取出。

---

## 用相鄰清單記住出口與花費

每筆路段是 `(起點, 終點, 秒數)`。這裡用第 03 課的無號整數 `u32` 存每段花費，總時間用範圍更大的 `u64`。`u64::from(cost)` 把路段花費轉成可和總時間相加的同型別數字。例題的總花費都在這個範圍內。

```rust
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

fn main() {
    let roads = [(0, 2, 8), (0, 1, 2), (1, 2, 3)];
    assert_eq!(travel_times(4, &roads, 0), vec![Some(0), Some(2), Some(5), None]);
    println!("石橋雖多一步，只要 5 秒");
}
```

有 `V` 個位置、`E` 條路時，建表和掃路段合計做 `O(V + E)` 的工作。堆積先放起點，每段路最多再帶來一筆更便宜的紀錄。堆積越大，加入或取出一筆的步數至多以對數速度增加，所以總時間是 `O(V + E log(E + 1))`。不算回傳的時間表，相鄰清單和堆積合計要 `O(V + E)` 額外空間。

要交給第 743 題時，可先把從 1 開始的編號轉成索引。有任一格是 `None` 就回傳 `-1`，每格都可到才掃一次找最大值。

---

## 自己試試

完成 `travel_times`。從 `start` 出發，交回按位置索引排好的最短時間。路段是單向的，位置索引都有效，秒數可以是 0。按 **Ctrl+R** 核對先找到較貴的路、過期紀錄、免費路段和走不到的地點。

```exercise
fn travel_times(count: usize, roads: &[(usize, usize, u32)], start: usize) -> Vec<Option<u64>> {
    todo!()
}
```

```check
fn main() {
    assert_eq!(travel_times(1, &[], 0), vec![Some(0)]);
    assert_eq!(travel_times(5, &[(0, 2, 8), (0, 1, 2), (1, 2, 3), (2, 3, 1)], 0),
               vec![Some(0), Some(2), Some(5), Some(6), None]);
    assert_eq!(travel_times(3, &[(1, 0, 0), (0, 1, 0), (0, 2, 4)], 1),
               vec![Some(0), Some(0), Some(4)]);
    assert_eq!(travel_times(3, &[(2, 1, 9), (2, 1, 2), (1, 0, 1)], 2),
               vec![Some(3), Some(2), Some(0)]);
    assert_eq!(travel_times(2, &[(0, 1, 1)], 1), vec![None, Some(0)]);
}
```

```solution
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
```
