## Find the first level-up threshold that's high enough

Capybara wants to find the first threshold on the level-up board that needs at least 6 points. The XP table is `[2, 4, 6, 6, 9]`. The thresholds are already sorted from small to large. The 6 in the middle qualifies, but there might be another 6 before it. If the middle were a 4, you'd know it and everything to its left is too low. Each time you judge the middle slot and cut the range left to check roughly in half, that's **binary search**.

Reuse lesson 12's half-open range `left..right`, which includes the left end and stops when it reaches the right end. Everything before the left end is already confirmed not good enough, and anything from the right end onward is already confirmed good enough. Each time, look at `mid = left + (right - left) / 2`.

- If the middle value is below the target, rule out the middle and everything to its left, and set `left = mid + 1`.
- If the middle value is high enough, either it or something further left could be the first one. Set `right = mid`, keeping the middle as a known good boundary.
- When `left == right`, that slot is the dividing line between the two sides. If the dividing line is exactly the length of the list, it means none of them were high enough.

| Range to check | mid | Read | New range |
| --- | --- | --- | --- |
| `0..5` | 2 | 6 | `0..2` |
| `0..2` | 1 | 4 | `2..2` |

```rust
fn first_at_least(xp: &[i32], target: i32) -> Option<usize> {
    let mut left = 0;
    let mut right = xp.len();
    while left < right {
        let mid = left + (right - left) / 2;
        if xp[mid] < target {
            left = mid + 1;
        } else {
            right = mid;
        }
    }
    if left < xp.len() {
        Some(left)
    } else {
        None
    }
}

fn main() {
    assert_eq!(first_at_least(&[2, 4, 6, 6, 9], 6), Some(2));
    println!("{:?}", first_at_least(&[2, 4, 5, 6, 6], 6));
}
```

Starting from 16 slots, the number of entries left to check goes down to at most 8, 4, 2, 1, 0. Doubling the input only adds about one more comparison. That's written `O(log n)` time, meaning how many times you can halve at most. It only stores the endpoints and the midpoint, so the space is `O(1)`.

> ⚠️ Intuition trap
>
> In `[2, 4, 6, 6, 6, 9]`, the first midpoint is index 3, and its value is 6, but the first one that qualifies is index 2. Keep shrinking until the range is empty. If the table is unsorted, such as `[2, 9, 4, 6]`, ruling out the left side when you see the 4 in the middle would miss the 9.

---

## Find the lowest speed that just clears the level

The side-scroller has several hot-spring boardwalk segments that are timed separately. Capybara runs just one segment per round. After reaching the end of a segment, even with energy to spare, Capybara has to wait for the next round to run the next segment. All the path lengths are positive integers. To finish everything within a limited number of rounds, what's the slowest whole-number speed you can pick? The faster the speed, the fewer rounds you need, or the same number. So if you line the speeds up in a row, first come the ones that run out of time, and then all the ones that work. Even without a list of speeds written out ahead of time, you can binary search for the first speed that works.

[LeetCode 875 · Koko Eating Bananas](https://leetcode.com/problems/koko-eating-bananas/) turns the segments into piles of bananas and the speed into how many bananas can be eaten per hour, handling at most one pile per hour. The speed is at least 1. The problem gives at least as many hours as there are piles, so a speed equal to the biggest pile always works. Take the biggest pile as the right end, and it's a good boundary from the start. Integer division drops the remainder, so if a pile has some left over, add one more hour. The code below uses lesson 04's `%` to check for a remainder.

Take piles of `[4, 8, 9]` and 5 hours as an example. Start from the smallest candidate speed, 1, and the known good end is 9.

| Speeds to check | Speed tried | Time needed | New range |
| --- | --- | --- | --- |
| `1..9` | 5 | 1 + 2 + 2 = 5 | `1..5` |
| `1..5` | 3 | 2 + 3 + 3 = 8 | `4..5` |
| `4..5` | 4 | 1 + 2 + 3 = 6 | `5..5` |

```rust
struct Solution;

fn fits(piles: &[i32], speed: i32, hours: i32) -> bool {
    let mut remaining = hours;
    for pile in piles {
        let mut cost = *pile / speed;
        if *pile % speed != 0 {
            cost += 1;
        }
        if cost > remaining {
            return false;
        }
        remaining -= cost;
    }
    true
}

impl Solution {
    pub fn min_eating_speed(piles: Vec<i32>, h: i32) -> i32 {
        let mut left = 1;
        let mut right = 1;
        for pile in &piles {
            if *pile > right {
                right = *pile;
            }
        }
        while left < right {
            let mid = left + (right - left) / 2;
            if fits(&piles, mid, h) {
                right = mid;
            } else {
                left = mid + 1;
            }
        }
        left
    }
}

fn main() {
    assert_eq!(Solution::min_eating_speed(vec![4, 8, 9], 5), 5);
    assert_eq!(Solution::min_eating_speed(vec![4, 8, 9], 3), 9);
    assert_eq!(Solution::min_eating_speed(vec![1], 1), 1);
    println!("Speed checks passed");
}
```

With `n` piles and a biggest pile of `m` bananas, you first make one pass to find the biggest pile. Testing one speed walks through at most all `n` piles, and you test about `log m` times at most, so the total time is `O(n × (1 + log m))`. The 1 accounts for the pass that finds the biggest pile, which has to scan even if the biggest pile is just 1 banana. Apart from the input, it stores only a few numbers, so the extra space is `O(1)`.

---

## Try it yourself

Finish the level-up board's `first_at_least`. The table is already sorted. Return the index of the first threshold that's high enough, or `None`. Use a half-open range that keeps getting shorter. Press **Ctrl+R** to check an empty table, everything qualifying, nothing qualifying, only the last slot qualifying, and repeated thresholds.

```exercise
fn first_at_least(xp: &[i32], target: i32) -> Option<usize> {
    todo!()
}
```

```check
fn main() {
    assert_eq!(first_at_least(&[], 6), None);
    assert_eq!(first_at_least(&[3], 3), Some(0));
    assert_eq!(first_at_least(&[3], 4), None);
    assert_eq!(first_at_least(&[2, 4, 6, 6, 6, 9], 6), Some(2));
    assert_eq!(first_at_least(&[2, 4, 6, 6, 9], 5), Some(2));
    assert_eq!(first_at_least(&[2, 4, 6], 1), Some(0));
    assert_eq!(first_at_least(&[2, 4, 6], 7), None);
    assert_eq!(first_at_least(&[2, 4, 6], 6), Some(2));
}
```

```solution
fn first_at_least(xp: &[i32], target: i32) -> Option<usize> {
    let mut left = 0;
    let mut right = xp.len();
    while left < right {
        let mid = left + (right - left) / 2;
        if xp[mid] < target {
            left = mid + 1;
        } else {
            right = mid;
        }
    }
    if left < xp.len() {
        Some(left)
    } else {
        None
    }
}
```

Take the tail end of a sorted table and move it to the front, so `[1, 2, 4, 5, 8]` becomes `[5, 8, 1, 2, 4]`. That's called a **rotation**. [LeetCode 33 · Search in Rotated Sorted Array](https://leetcode.com/problems/search-in-rotated-sorted-array/) looks for a given value, and [LeetCode 153 · Find Minimum in Rotated Sorted Array](https://leetcode.com/problems/find-minimum-in-rotated-sorted-array/) looks for the smallest value. Both use numbers that are all different. Draw out the midpoint first and see which side is still sorted, or compare the midpoint with the rightmost value to guess which side the minimum is on.
