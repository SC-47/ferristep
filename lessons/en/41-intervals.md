## Merge when the Warm Soak is active

Capybara has taken several hot-spring soaks, and each one gives a "Warm Soak" buff. When two Warm Soaks are active at the same moment, the effect still counts only once. To show on screen when the Warm Soak is active, you merge the overlapping time spans.

An **interval** uses a start and an end to describe a range. The Warm Soak uses a **closed interval** `[start, end]`, where both ends count as active time. If two spans share an endpoint, that moment is active in both. The merge-intervals problem uses the same rule, and asks you to combine overlapping intervals into spans that don't overlap. [LeetCode 56 · Merge Intervals](https://leetcode.com/problems/merge-intervals/)

Sort by start time first, then read from left to right. If the new span starts before the last span ends, or exactly when it ends, update the last span's end to the later of the two. If the new span starts later, there's a gap in between. Later start times can only be later still, so you can start a new span.

---

## Track when the Warm Soak is active, span by span

The spans you receive are `[8, 9], [3, 6], [1, 3], [2, 2]`. The table below is sorted by start.

| Span read | What to do | Merged spans |
| --- | --- | --- |
| [1, 3] | the first span, put it in as is | [1, 3] |
| [2, 2] | already inside the previous span | [1, 3] |
| [3, 6] | shares second 3, extend to 6 | [1, 6] |
| [8, 9] | there's a gap after second 6, start a new span | [1, 6], [8, 9] |

> ⚠️ Intuition trap
>
> When you read `[2, 2]`, if you replaced the old end 3 with the new end 2, you'd lose a stretch of Warm Soak. When merging, take the later end, so both spans' original active time is kept.

---

## For test slots, pick the one that ends earlier

The hot spring has only one pool. You want to test several Warm Soak recipes in turn and keep as many non-conflicting bookings as possible. A booking uses a **half-open interval** `[start, end)`, which includes the start and is released at the moment the end arrives. So `[2, 4)` and `[4, 6)` can be scheduled back to back. The remove-intervals problem also allows ends to touch, and asks for the fewest intervals to remove. The total number of intervals minus the most you can keep is the answer. [LeetCode 435 · Non-overlapping Intervals](https://leetcode.com/problems/non-overlapping-intervals/)

Sort by end time first, and each time pick the one that ends earliest among the spans that fit. If some schedule with the most bookings starts with a different span, you can swap its first span for the one that ends earliest. After the swap, no later span is delayed, and the count stays the same. Keep choosing for the remaining gap with the same reason. This is the greedy approach from lesson 40.

| Read by end time | Action | Latest end |
| --- | --- | --- |
| [2, 4) | keep | 4 |
| [4, 6) | fits exactly, keep | 6 |
| [1, 7) | overlaps with the chosen spans, skip | 6 |
| [6, 8) | fits exactly, keep | 8 |

> ⚠️ Intuition trap
>
> If you pick `[1, 7)`, which starts earliest, it blocks the other three. When merging Warm Soaks, equal endpoints join into one span, but when scheduling bookings, equal endpoints let you keep both. Each problem has its own endpoint rule.

---

## Sort by start or by end

Store each span as `(start, end)`. `sort_by_key` lets us choose what to sort by. `|(start, _)| *start` copies the start out of the borrowed pair of numbers, and `_` skips the end. `last_mut()` borrows the last slot of the result list so you can change it, and gives `None` if no interval has been added yet.

```rust
fn merge_buffs(buffs: &[(i32, i32)]) -> Vec<(i32, i32)> {
    let mut sorted = buffs.to_vec();
    sorted.sort_by_key(|(start, _)| *start);
    let mut merged: Vec<(i32, i32)> = Vec::new();

    for (start, end) in sorted {
        if let Some((_, last_end)) = merged.last_mut() {
            if start <= *last_end {
                *last_end = (*last_end).max(end);
                continue;
            }
        }
        merged.push((start, end));
    }
    merged
}

fn max_bookings(bookings: &[(i32, i32)]) -> usize {
    let mut sorted = bookings.to_vec();
    sorted.sort_by_key(|(_, end)| *end);
    let mut last_end = None;
    let mut kept = 0;

    for (start, end) in sorted {
        if let Some(previous_end) = last_end {
            if start < previous_end {
                continue;
            }
        }
        last_end = Some(end);
        kept += 1;
    }
    kept
}

fn main() {
    let buffs = [(8, 9), (3, 6), (1, 3), (2, 2)];
    assert_eq!(merge_buffs(&buffs), vec![(1, 6), (8, 9)]);
    let bookings = [(6, 8), (1, 7), (4, 6), (2, 4)];
    let removed = bookings.len() - max_bookings(&bookings);
    assert_eq!(removed, 1);
    println!("Warm Soaks merge into two spans, and three bookings can be kept");
}
```

Both approaches sort first, then sweep through the `n` spans once. The number of comparisons needed to sort grows a little faster, so the total time is `O(n log n)` for `n ≥ 2`. Here `to_vec()` copies the spans before sorting, and the copy plus the sorting scratch space need at most `O(n)` extra space together. The merged list that you return isn't counted.

---

## Try it yourself

Finish `merge_buffs` and `max_bookings`. The first merges Warm Soaks as closed intervals and returns the result arranged by start time, and a start may equal an end. The second counts the most bookings you can keep using half-open intervals, where each span's start is strictly earlier than its end. The input can be an empty list, and it might not be sorted. Press **Ctrl+R** to check containment, overlaps that join into one span, touching endpoints, and a case where the earliest start blocks the other spans.

```exercise
fn merge_buffs(buffs: &[(i32, i32)]) -> Vec<(i32, i32)> {
    todo!()
}

fn max_bookings(bookings: &[(i32, i32)]) -> usize {
    todo!()
}
```

```check
fn main() {
    assert_eq!(merge_buffs(&[]), vec![]);
    assert_eq!(merge_buffs(&[(8, 9), (3, 6), (1, 3), (2, 2)]), vec![(1, 6), (8, 9)]);
    assert_eq!(merge_buffs(&[(4, 5), (1, 2), (2, 4), (2, 2)]), vec![(1, 5)]);
    assert_eq!(merge_buffs(&[(0, 0), (-2, -1)]), vec![(-2, -1), (0, 0)]);
    assert_eq!(max_bookings(&[]), 0);
    assert_eq!(max_bookings(&[(6, 8), (1, 7), (4, 6), (2, 4)]), 3);
    assert_eq!(max_bookings(&[(-5, -2), (-2, 1), (-5, -2)]), 2);
    assert_eq!(max_bookings(&[(0, 4), (1, 3), (2, 5)]), 1);
}
```

```solution
fn merge_buffs(buffs: &[(i32, i32)]) -> Vec<(i32, i32)> {
    let mut sorted = buffs.to_vec();
    sorted.sort_by_key(|(start, _)| *start);
    let mut merged: Vec<(i32, i32)> = Vec::new();

    for (start, end) in sorted {
        if let Some((_, last_end)) = merged.last_mut() {
            if start <= *last_end {
                *last_end = (*last_end).max(end);
                continue;
            }
        }
        merged.push((start, end));
    }
    merged
}

fn max_bookings(bookings: &[(i32, i32)]) -> usize {
    let mut sorted = bookings.to_vec();
    sorted.sort_by_key(|(_, end)| *end);
    let mut last_end = None;
    let mut kept = 0;

    for (start, end) in sorted {
        if let Some(previous_end) = last_end {
            if start < previous_end {
                continue;
            }
        }
        last_end = Some(end);
        kept += 1;
    }
    kept
}
```
