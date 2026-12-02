## The path with fewer steps can take longer

The Grass Imp wants to walk from the meadow to Capybara. One step across the sand takes 8 seconds, while going over the stone bridge takes two steps but only 5 seconds. Lesson 34's **BFS** finds the fewest steps when every step costs the same. This time every edge has its own cost, so we have to compare how long the edges add up to. The cost attached to an edge is also called its **weight**.

First record every place's arrival time as `None`, meaning no route has been found yet. The start has already arrived, so record it as `Some(0)`. Use lesson 32's min-heap to hold `(time, place)`. Each time, take out the entry with the smallest time, then try every one-way road leaving that place. This method is called **Dijkstra's algorithm**, and here every road cost is an integer greater than or equal to zero.

In the network-delay problem, a signal can travel along several one-way links at the same time. First work out the earliest time each place receives the signal, then find the latest of those, and you know when everywhere has received it. If even one place never gets it, the problem says to report `-1`. The game keeps each place's result first, and uses `None` for places that never receive it. [LeetCode 743 · Network Delay Time](https://leetcode.com/problems/network-delay-time/)

---

## Update when you find a cheaper route

Start from 0. Going straight across the sand, 0 → 2, takes 8 seconds. Taking the stone bridge first, 0 → 1, takes 2 seconds, and then 1 → 2 takes 3 seconds. Nothing leads into place 3. The pending entries in the table below are listed in the order they come out.

| Taken out (seconds, place) | Updates | Entries still waiting |
| --- | --- | --- |
| Nothing yet | Start recorded as 0 seconds | (0, 0) |
| (0, 0) | 1 recorded as 2 seconds, 2 as 8 seconds | (2, 1), (8, 2) |
| (2, 1) | 2 updated to 5 seconds | (5, 2), (8, 2) |
| (5, 2) | no roads left to follow | (8, 2) |
| (8, 2) | stale entry, skipped | empty |

> ⚠️ Intuition trap
>
> The first time you discover 2, all you know is that there's an 8-second route. After you update it to 5 seconds, the heap still holds the original 8-second entry. When you take it out, compare it with the current table first, and skip it if the times differ.

Why can you be sure of the answer when you take out the newest smallest entry? Suppose there were a faster route. On its way from a settled place to the first unsettled place, it would already cost less than this entry, because the rest of the route can only add zero or positive costs. That smaller time would have been put in the heap when you passed the previous stop, so it should have come out earlier.

---

## Keep the exits and their costs in an adjacency list

Each road is `(start, end, seconds)`. Here we store each road's cost as the unsigned integer `u32` from lesson 03, and the total time as the larger `u64`. `u64::from(cost)` turns the road's cost into a number of the same type, so it can be added to the total time. The example's total costs all fit in this range.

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
    println!("The stone bridge has an extra step, yet takes only 5 seconds");
}
```

With `V` places and `E` roads, building the tables and scanning the roads together do `O(V + E)` work. The heap starts with the start, and each road brings in at most one more cheaper entry. As the heap grows, the steps to add or remove one entry grow at most logarithmically, so the total time is `O(V + E log(E + 1))`. Not counting the returned time table, the adjacency list and the heap together need `O(V + E)` extra space.

To hand this in for problem 743, first convert the numbering that starts at 1 into indexes. If any cell is `None`, return `-1`. Only when every cell is reachable do you scan once for the maximum.

---

## Try it yourself

Finish `travel_times`. Starting from `start`, return the shortest times arranged by place index. Roads are one-way, all place indexes are valid, and a road can take 0 seconds. Press **Ctrl+R** to check finding the pricier route first, stale entries, free roads, and places you can't reach.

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
