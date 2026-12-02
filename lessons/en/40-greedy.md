## Can Capybara jump to the last stone?

Each platform is labeled with the farthest distance you can jump forward from it. Standing on a platform marked 2, you can jump forward one or two tiles. A platform marked 0 can't jump any farther. Capybara starts on the first platform and only wants to know whether it can reach the last one.

The jumping problem turns the platforms into a list of numbers, and asks whether you can get from the first cell to the last. Try the list `[2, 3, 0, 1, 0]` first. [LeetCode 55 · Jump Game](https://leetcode.com/problems/jump-game/)

> ⚠️ Intuition trap
>
> If the first jump goes as far as possible, you land on index 2 and can't jump any more. If you jump to index 1 first, you can jump straight to index 4. Each step can look like the easy choice, yet the whole route may be a dead end.

Keeping just one choice that's enough to solve the problem, and being able to explain why throwing away the other options is still safe, is called a **greedy** approach. What this problem keeps is the farthest position that's reachable right now, and the program doesn't have to decide where the next landing will be.

---

## Sweep every platform you can reach

Use `farthest` to record the farthest index you can currently reach, starting at 0. As you sweep forward, only count a platform's jump distance when its index is within the reachable range.

| Reached | Where it can jump | Reachable range after the update |
| --- | --- | --- |
| 0 | 1, 2 | 0 to 2 |
| 1 | 2, 3, 4 | 0 to 4 |
| End 4 is reachable | can stop | 0 to 4 |

Why is storing just the farthest spot enough? From a reachable position you can jump 1 tile, or any longer distance that doesn't go past the limit. So the new positions you can reach form one whole stretch, and it connects with the old range with no gaps. If the next index is already outside the range, none of the later platforms you haven't reached can help extend it.

---

## Stop when you're out of range

If the game has no platforms, there's no end to reach, so return `false`. Before working out how far you can extend, use `jump.min(last - index)` to cap the jump limit at the end, so the index addition never goes past the end.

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
    println!("After trying the reachable platforms, the end is reachable");
}
```

With `n` platforms, each one is read at most once, so the time is `O(n)`. You only keep the end, the current index, this tile's distance, and the farthest position so far, so even with more platforms you use just a constant `O(1)` of extra space.

---

## Try it yourself

Finish `can_reach_end`. Each number is the maximum number of tiles you can jump forward from that cell. Return `false` for an empty list. Press **Ctrl+R** to check starting right at the end, jumping over a zero, getting cut off by a zero, and failing when the first step jumps the farthest.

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
