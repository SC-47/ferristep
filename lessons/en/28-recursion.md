## Hand the rest of the loot to the same function

Capybara picks up the Orange Dart, weighing 2, then the Hot-Spring Towel Cape, weighing 5, then the Soakgrass Ring, weighing 3. The results screen has to show the weights in reverse order. With lesson 06's calls and returns, you can do it like this: each time, remember the first piece, hand the rest to the same function, and only write the first piece into the result after the function comes back.

A function that calls itself is called **recursion**. When you write one, answer two questions first.

- **Where does it stop?** When there's no loot at all, just `return;`. This is the **stopping condition**, the case where it doesn't need to call itself again.
- **How does it get smaller?** When there's still something left, hand over only the slice starting at index 1. Every call handles one fewer piece, so it eventually reaches an empty slice.

| Step | What this call does | Display list |
| --- | --- | --- |
| 1 | Remember 2, call to handle `[5, 3]` | Empty |
| 2 | Remember 5, call to handle `[3]` | Empty |
| 3 | Remember 3, call to handle `[]` | Empty |
| 4 | Empty slice, return right away | Empty |
| 5 | Back in call 3, add 3 | `[3]` |
| 6 | Back in call 2, add 5 | `[3, 5]` |
| 7 | Back in call 1, add 2 | `[3, 5, 2]` |

---

## Only add the weight to the list after coming back

Use one `Vec` to hold the result, and have every call lend the right to change that same list downward. When you call `record_reverse(&weights[1..], out)`, Rust temporarily lends the right to change `out` to the inner call. When it comes back, that loan ends, and only then can the outer call carry on with `out.push(first)`. Recall lesson 10: only one place at a time can use that right to change.

```rust
fn record_reverse(weights: &[i32], out: &mut Vec<i32>) {
    if weights.is_empty() {
        return;
    }
    let first = weights[0];
    record_reverse(&weights[1..], out);
    out.push(first);
}

fn main() {
    let weights = [2, 5, 3];
    let mut display = Vec::new();
    record_reverse(&weights, &mut display);
    assert_eq!(display, vec![3, 5, 2]);
    println!("{display:?}");
}
```

> ⚠️ Intuition trap
>
> Since every call uses the same name `first`, it's easy to guess that the final 3 will overwrite the 2 and the 5. Recall lesson 08: every call that hasn't returned yet leaves its own scratch data on the stack in memory, so when you come back, you can read that call's own `first`. When the empty-slice call returns, only its own scratch space is reclaimed.

Each piece is read once and added once, so the time is `O(n)`. The result list is counted separately. At the deepest point, `n + 1` calls haven't finished yet, and each keeps a fixed amount of data, so the extra space is `O(n)`. Try guessing what order the result would come out in if you moved the `push` to before the call.

---

## A problem can also shrink a little each time

[LeetCode 342 · Power of Four](https://leetcode.com/problems/power-of-four/) asks whether an integer can be reached by starting at 1 and multiplying by 4 each time. Look at the multiplication in reverse. If the number equals 1, it succeeds. If it's less than 1, or dividing by 4 leaves a remainder, it fails. In every other case, divide the number by 4 and hand it to the same function to decide. Block 0 out first, because 0 divided by 4 is still 0, and it can never shrink down to 1.

| What this call received | What it does | What it finally returns |
| --- | --- | --- |
| 64 | Call to handle 16 | `true` |
| 16 | Call to handle 4 | `true` |
| 4 | Call to handle 1 | `true` |
| 1 | Stop, hand back first | `true` |

```rust
struct Solution;

impl Solution {
    pub fn is_power_of_four(n: i32) -> bool {
        if n == 1 {
            return true;
        }
        if n < 1 || n % 4 != 0 {
            return false;
        }
        Solution::is_power_of_four(n / 4)
    }
}

fn main() {
    assert_eq!(Solution::is_power_of_four(64), true);
    assert_eq!(Solution::is_power_of_four(8), false);
    assert_eq!(Solution::is_power_of_four(0), false);
    assert_eq!(Solution::is_power_of_four(-4), false);
    println!("Power-of-four checks passed");
}
```

The last line leaves out `return` and hands the shrunken problem's result back to the caller unchanged. For positive integers, shrinking to a quarter each time has the same cost as lesson 27's repeated halving, written `O(log n)`, where `n` here is the size of the integer. Each level keeps a fixed amount of call data, so the extra space is also `O(log n)`. Anything below 1 ends right at the start.

---

## Try it yourself

Finish `record_reverse`. The borrowed `out` may already hold some weights. Keep what's in it, and attach the new weights to the end in reverse. Use self-calls, so that each call handles a shorter slice, and only add weights on the way back. Press **Ctrl+R** to check an empty slice, a single piece, two pieces of equal weight, and an output list that already has contents.

```exercise
fn record_reverse(weights: &[i32], out: &mut Vec<i32>) {
    todo!()
}
```

```check
fn main() {
    let mut out = Vec::new();
    record_reverse(&[], &mut out);
    assert_eq!(out, Vec::<i32>::new());
    record_reverse(&[2, 5, 3], &mut out);
    assert_eq!(out, vec![3, 5, 2]);
    record_reverse(&[8], &mut out);
    assert_eq!(out, vec![3, 5, 2, 8]);
    record_reverse(&[4, 4, 1], &mut out);
    assert_eq!(out, vec![3, 5, 2, 8, 1, 4, 4]);
    record_reverse(&[], &mut out);
    assert_eq!(out, vec![3, 5, 2, 8, 1, 4, 4]);
}
```

```solution
fn record_reverse(weights: &[i32], out: &mut Vec<i32>) {
    if weights.is_empty() {
        return;
    }
    let first = weights[0];
    record_reverse(&weights[1..], out);
    out.push(first);
}
```
