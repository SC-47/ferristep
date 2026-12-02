## Every move waits for its prerequisites

Capybara has to learn Orange Balance before practicing Orange Toss and Soak Shield. Orange Soak Circle needs both of those, and Lazy Fishing can be learned any time. Starting from lesson 20's skill setup, this time you'll add prerequisites to every move, and also check whether the design can get stuck.

Use the graph from lesson 34. Each move is a node, and each requirement is a directed edge from the prerequisite move to the move it unlocks. An edge you can only follow in the direction of its arrow is a **directed edge**, and the whole graph is a **directed graph**. The number of arrows pointing into a move is its **in-degree**. At the start Capybara hasn't learned anything, so the in-degree is the number of prerequisites not yet met.

| ID | Skill | Prerequisites | Unmet at start |
| --- | --- | --- | --- |
| 0 | Orange Balance | none | 0 |
| 1 | Orange Toss | Orange Balance | 1 |
| 2 | Soak Shield | Orange Balance | 1 |
| 3 | Orange Soak Circle | Orange Toss, Soak Shield | 2 |
| 4 | Lazy Fishing | none | 0 |

[LeetCode 207 · Course Schedule](https://leetcode.com/problems/course-schedule/) asks whether you can finish every course, given each course's prerequisites. [LeetCode 210 · Course Schedule II](https://leetcode.com/problems/course-schedule-ii/) goes a step further and asks you to hand back a valid order to take them in. Putting every arrow's start before its end is called **topological sorting**.

---

## Unlock moves one by one from the ready list

First put every skill with 0 unmet prerequisites in the queue. Each time you take one out, add it to the learning order and subtract 1 from each move it points to. When a count drops to 0, add that move to the queue.

Orange Balance unlocks Orange Toss and Soak Shield, and only when both are done does Orange Soak Circle unlock. The moves you can learn at the start are Orange Balance and Lazy Fishing. The numbers in the table below are listed in skill ID order, 0 to 4, and show the unmet counts after each step.

| Learned | Unmet counts | Ready now, queue front → back |
| --- | --- | --- |
| Orange Balance | 0, 0, 0, 2, 0 | Lazy Fishing, Orange Toss, Soak Shield |
| Lazy Fishing | 0, 0, 0, 2, 0 | Orange Toss, Soak Shield |
| Orange Toss | 0, 0, 0, 1, 0 | Soak Shield |
| Soak Shield | 0, 0, 0, 0, 0 | Orange Soak Circle |
| Orange Soak Circle | 0, 0, 0, 0, 0 | empty |

> ⚠️ Intuition trap
>
> After learning Orange Toss, Orange Soak Circle is still waiting for Soak Shield. There's no prerequisite arrow between Orange Toss and Soak Shield, so they can swap places and the order is still valid. But if you also required Orange Balance to be learned after Orange Soak Circle, that makes a cycle. Even though you could learn Lazy Fishing first, you'd get stuck on the other four moves.

When the queue is empty but some moves haven't been queued, follow their unmet prerequisites backward. Each of those moves is still blocked by at least one prerequisite, and there are only finitely many moves, so you must eventually return to a move you've already visited. That's a cycle.

---

## Track arrows and counts with two tables

Use `unlocks[before]` to record which skills are affected once `before` is learned, and `missing[after]` to record how many moves `after` is still waiting for. Each input pair is `(prerequisite, follow-up)`. In LeetCode 207 and 210, the course pairs are `[follow-up, prerequisite]`, so swap them before passing them to the function below. Here, skill IDs start at 0 and are smaller than the total number of skills.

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
    println!("Skill prerequisite check passed");
}
```

If a problem only asks "can you finish them all" like problem 207, you can just check whether the return value is `Some`. Problem 210 needs the order itself, and returns an empty list when there's a cycle. Here `Some(vec![])` means zero moves, all already ordered, and `None` means some moves are left that can't be ordered.

With `V` skills and `E` prerequisites, you first scan every skill and every prerequisite to build the tables. After that, each skill enters and leaves the queue at most once, and each arrow is handled at most once more, so the time is `O(V + E)`. Not counting the returned order, the adjacency list, the unmet counts, and the queue together need `O(V + E)` extra space.

---

## Try it yourself

Finish `skill_order`. Every `(prerequisite, follow-up)` pair in the input uses valid IDs. On success, return a valid order that contains every skill, and if it gets stuck in a cycle, return `None`. If several valid orders exist, any one will do. Press **Ctrl+R** to check multiple prerequisites, independent branches, no skills, moves that depend on each other, and a move that depends on itself.

```exercise
use std::collections::VecDeque;

fn skill_order(count: usize, needs: &[(usize, usize)]) -> Option<Vec<usize>> {
    todo!()
}
```

```check
fn verify(count: usize, needs: &[(usize, usize)]) {
    let order = skill_order(count, needs).expect("should find an order");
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
