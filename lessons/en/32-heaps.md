## Play the earliest event first

Capybara is setting up fireworks at the hot spring. At second 8 an orange drops, at second 3 steam shoots up, and at second 3 a bell rings too. For events in the same second, play the one with the smaller event number first. New events may be added while the game is running, and each time you only need to know the next one.

In this lesson, a **heap** is a data structure used to decide the order things come out in. Lesson 08 also used "heap" to mean a block of memory, and the two words stand for different ideas. Rust's `BinaryHeap` by default keeps the largest value in the easiest place to reach. `push` adds an item, `peek` borrows a look at the next one, and `pop` takes out the next one, and an empty heap gives `None`.

For time, you want the smallest value first, and you can use `Reverse(value)` to flip the direction of comparison. Store each event as a `(time, id)` pair of numbers, which compares the time first and only compares the id when the times tie. With `Reverse((time, id))`, you take out the event with the smallest time first, and among equal times, the smallest id.

| Action | Next one that peek borrows a look at |
| --- | --- |
| Add (8, 0) | (8, 0) |
| Add (3, 2) | (3, 2) |
| Add (3, 1) | (3, 1) |
| Pop (3, 1) | (3, 2) |
| Pop (3, 2) | (8, 0) |

> ⚠️ Intuition trap
>
> With the default `BinaryHeap`, you'd get the second-8 event first. A heap only promises the priority item for the next `pop`, and reading the heap's items one by one may show them out of order.

---

## Keep the top k

[LeetCode 215 · Kth Largest Element in an Array](https://leetcode.com/problems/kth-largest-element-in-an-array/) asks for the value in the `k`th place, counting from largest to smallest, in a list of numbers, where repeated values each take up a place. Think of it as the score in `k`th place on the playtest leaderboard. Each time a new score arrives, use a heap that gives out the smallest value first, and keep the top `k` you've seen. Once there are more than `k`, remove the smallest. The smallest one left at the end is the `k`th place.

The scores come in as 5, 2, 8, 8, and you look for 2nd place. In the table, the kept values are written from small to large, to make it easier to read.

| Read | Removed | Kept | Current smallest |
| --- | --- | --- | --- |
| 5 | None | 5 | 5 |
| 2 | None | 2, 5 | 2 |
| 8 | 2 | 5, 8 | 5 |
| 8 | 5 | 8, 8 | 8 |

```rust
use std::cmp::Reverse;
use std::collections::BinaryHeap;

fn kth_largest(scores: &[i32], k: usize) -> Option<i32> {
    if k == 0 || k > scores.len() {
        return None;
    }
    let mut leaders = BinaryHeap::new();
    for &score in scores {
        leaders.push(Reverse(score));
        if leaders.len() > k {
            leaders.pop();
        }
    }
    let &Reverse(score) = leaders.peek().unwrap();
    Some(score)
}

fn main() {
    assert_eq!(kth_largest(&[5, 2, 8, 8], 2), Some(8));
    assert_eq!(kth_largest(&[5, 2, 8, 8], 3), Some(5));
    println!("Playtest leaderboard checks passed");
}
```

`let &Reverse(score)` reads the score out of the borrowed wrapper. Since you've already confirmed `1 <= k <= scores.len()`, there are always `k` entries at the end, so `unwrap()` succeeds. When the heap holds `s` entries, adding or removing takes about `log s` adjustment steps at most, and peeking takes just one step. In the code above, each entry is pushed at most once and popped at most once, and the heap holds at most `k + 1` entries, so the time is `O(n log(k + 1))` and the extra space is `O(k)`. When `k` is far smaller than `n`, you only have to tidy this small heap each time, and you skip the work of sorting the whole leaderboard.

---

## Try it yourself

Finish `upcoming`. Events are represented as `(time, id)`. Use a `BinaryHeap` and `Reverse` to take out the first `count` events. Every input entry has to be counted in the schedule, and events at the same time go by increasing id. If the events run out first, finish early. Press **Ctrl+R** to check out-of-order events, the same second, an empty list, taking zero, and running out early. You can first hand all the events to `BinaryHeap::from`, which can turn a `Vec` into a heap directly.

```exercise
use std::cmp::Reverse;
use std::collections::BinaryHeap;

fn upcoming(events: &[(u32, u32)], count: usize) -> Vec<(u32, u32)> {
    todo!()
}
```

```check
fn main() {
    let events = [(8, 0), (3, 2), (3, 1), (5, 4), (3, 1)];
    assert_eq!(upcoming(&events, 2), vec![(3, 1), (3, 1)]);
    assert_eq!(upcoming(&events, 20), vec![(3, 1), (3, 1), (3, 2), (5, 4), (8, 0)]);
    assert_eq!(upcoming(&events, 0), vec![]);
    assert_eq!(upcoming(&[], 5), vec![]);
    assert_eq!(upcoming(&[(0, 4)], 1), vec![(0, 4)]);
}
```

```solution
use std::cmp::Reverse;
use std::collections::BinaryHeap;

fn upcoming(events: &[(u32, u32)], count: usize) -> Vec<(u32, u32)> {
    if count == 0 {
        return Vec::new();
    }
    let items: Vec<_> = events.iter().map(|&event| Reverse(event)).collect();
    let mut waiting = BinaryHeap::from(items);
    let mut result = Vec::new();
    for _ in 0..count {
        let Some(Reverse(event)) = waiting.pop() else { break; };
        result.push(event);
    }
    result
}
```

Building the whole heap at once with `BinaryHeap::from` takes `O(n)` time, and then each event you take out costs at most `O(log(n + 1))`. The total time to take `t` events is `O(n + t log(n + 1))`, and apart from the result, the heap takes `O(n)` space.

In [LeetCode 621 · Task Scheduler](https://leetcode.com/problems/task-scheduler/), after a task of one kind runs, you have to wait some number of time slots before the same kind can run again, and the goal is to finish all the tasks as early as possible. Think about when each kind of task can come back to wait on standby, and which kind to pick first among the waiting tasks. [LeetCode 703 · Kth Largest Element in a Stream](https://leetcode.com/problems/kth-largest-element-in-a-stream/) is the version of the playtest leaderboard where new scores keep arriving. In [LeetCode 295 · Find Median from Data Stream](https://leetcode.com/problems/find-median-from-data-stream/), the middle value shifts with each new number, so try keeping the smaller half and the larger half apart.
