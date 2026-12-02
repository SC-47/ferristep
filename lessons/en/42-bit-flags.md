## Pack three effect switches into one number

Capybara's level has three settings: Magnet, Light Pull, and Respawn Point. Each can be switched on or off on its own. You could do it with three booleans, or you could store them all in one unsigned integer. Just as each decimal place can hold 0 to 9, each **binary** place holds only 0 or 1. One such place is called a **bit**, numbered from the right starting at 0. A number starting with `0b` is written directly in binary, for example `0b101` is 5 in decimal, which is 4 + 1.

| Effect | Bit number | When it's the only one on |
| --- | --- | --- |
| Magnet | 0 | 001 |
| Light Pull | 1 | 010 |
| Respawn Point | 2 | 100 |

`1_u32 << bit` takes the number that has only the rightmost place set to 1 and shifts it left by `bit` places. That's called a **left shift**. A `u32` has 32 places, so the valid bit numbers here are 0 to 31. A number built to work on specific bits is called a **mask**.

When you apply a bitwise operation to two numbers, each place is computed on its own:

- AND (`&`) gives 1 only when both sides are 1. `flags & mask` keeps only the chosen place, and a nonzero result means it's on.
- OR (`|`) gives 1 when either side is 1. `flags | mask` turns the chosen place on.
- NOT (`!`) swaps every 0 and 1. `flags & !mask` turns the chosen place off, since ANDing the other places with 1 keeps their original values.
- XOR (`^`) gives 1 only when the two sides differ. `flags ^ mask` flips the chosen place.

---

## Change the three switches one by one

The table lists only the three rightmost places. Start with a setting where only Light Pull is on.

| Action | Bit expression | Result |
| --- | --- | --- |
| Turn on Magnet | `010 OR 001` | 011 |
| Turn on Magnet again | `011 OR 001` | 011 |
| Check Respawn Point | `011 AND 100` | 000, it's off |
| Turn off Light Pull | `011 AND 101` | 001 |
| Flip Respawn Point | `001 XOR 100` | 101 |
| Flip Respawn Point again | `101 XOR 100` | 001 |

> ⚠️ Intuition trap
>
> OR works place by place. Turning on the same place twice still gives 1, and it never carries over the way addition does. XOR flips the same place twice and brings it back to where it started. A clear "turn on" button in a menu should use OR.

---

## Use XOR to find the one entry without a partner

The game logs each effect once when it starts and once when it's released, and both entries use the same ID. If just one effect is missing its release entry, you can find the one ID that appears only once. The single-number problem also has just one unpaired number, and every other number appears exactly twice. [LeetCode 136 · Single Number](https://leetcode.com/problems/single-number/)

Start from 0 and XOR your way along the list. The same number flips the same set of bits twice, so even when they're far apart, the effects cancel out. In the end only the unpaired ID is left.

| ID read | Running value (binary) | Running value (decimal) |
| --- | --- | --- |
| nothing read yet | 000 | 0 |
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
    println!("Switch and release log check passed");
}
```

Each check, turn on, or turn off of one switch does a fixed number of `u32` operations, so both the time and the extra space are `O(1)`. With `n` effect log entries, finding the unpaired ID scans `n` entries and keeps just one running value, so the time is `O(n)` and the extra space is `O(1)`.

---

## Try it yourself

Finish `is_on`, `enable`, and `disable`, which check, turn on, and turn off one bit. Every `bit` is between 0 and 31. `enable` and `disable` return the new settings value. Press **Ctrl+R** to check turning on twice, turning off twice, other bits keeping their values, and the highest bit.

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

## Project: Skill tree and level planner

Before setting out, Capybara needs to know three things: whether the skills can be put in an order that respects the prerequisites, the least time to reach the respawn point, and how much defense it can bring across the narrow bridge. Each of the three results is computed separately. A skill tree with a cycle can still have its route checked, and even if the respawn point can't be reached, the gear can still be worked out first.

Put lesson 35's `skill_order`, lesson 37's `travel_times`, and lesson 39's `best_defense` into the same program below. You can go back to those lessons and look for their "Try it yourself" solutions. Call the three functions and put the results into the matching fields of `Plan`. For the time table, take the cell at `checkpoint`. Try it with the stone-bridge roads and the narrow-bridge gear data: it takes 5 seconds to reach the respawn point, and with a weight limit of 6 the highest defense is 9.

Skills and places each have their own numbering. A prerequisite pair is `(prerequisite, follow-up)`, a one-way road is `(start, end, seconds)`, and a piece of gear is `(weight, defense)`. All indexes are valid, road costs are non-negative, and gear weights are positive. Press **Ctrl+R** to check a valid order, a cycle, a shortcut found later, an unreachable place, and the weight boundary.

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

## Ideas you can take with you

When you meet a new problem, first write down the input, the output, and two or three small examples, including the smallest case and the one that's easiest to guess wrong. Ask yourself what you're repeating right now, and what rule in the problem lets you do less work, and then pick an approach.

| What clue does the problem give? | Which approach to think of first? |
| --- | --- |
| Repeatedly asking whether a value exists or how many times it appears | A hash map or set to remember the values you've seen |
| Looking at a continuous stretch, where old data can be reused as the ends move | A sliding window; two pointers when candidates can be ruled out from both ends |
| Moving forward, with the most recently added item handled first | A stack; to find the next larger value, keep the stack in a fixed size order |
| Data already sorted, where each step can rule out half | Binary search |
| Data linked in a chain, split into many paths, or sharing the start of a text | Walk a linked list stop by stop, traverse a tree, or look up a Trie letter by letter |
| Always needing the next smallest or largest value | A heap |
| Trying every combination, where you can take back a choice after making it | Backtracking; recursion can hand the later choices to the next level |
| Asking where you can get to, how far, or what must be done first | DFS or Flood Fill for one region; BFS for equal costs, Dijkstra for non-negative costs that differ; topological sort for prerequisites |
| Adding two-way links over and over, asking only whether things are in the same group | Union-find |
| Several ways to choose that reuse the same small answer | Dynamic programming; define each cell and the fill order first |
| You can explain why picking one first never loses a good answer | Greedy; for time spans, also settle the endpoint rule and the sorting key first |
| A few independent switches, or data that can cancel out in pairs | Bit operations |

These approaches, the order of the step-by-step walks, and the way Big-O is counted all carry over to other languages. When writing in Rust, double-check that indexes are `usize`, whether the integers fit, whether text is counted in bytes or in characters, and whether you're currently reading a borrow, modifying through a borrow, or handing over ownership of a node.

Pick a problem of a kind you haven't done yet from this part. First state the problem's clues and the data you need to keep, work through one ordinary case and one edge case by hand, and then write the code. Finally, say in one sentence how the time and extra space change roughly when the data doubles.
