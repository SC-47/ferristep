## Get the backpack rules straight first

Capybara needs to carry two pieces of gear through the weighing gate in your game. The Orange Dart weighs 2, the Hot-Spring Towel Cape weighs 5, and the Soakgrass Ring weighs 3. The gate wants a total weight of exactly 7. You can find the two pieces by hand first, then hand your method over to the program.

1. **Restate it.** I give you the weights in their original order, plus a target. You hand back the indexes of two different pieces of gear. If no pair adds up, hand back `None`. Different pieces may weigh the same.
2. **List examples.** Write down the expected results first. Until the program is finished, they're the only answers you can check against.

| Weights | Target | Expected |
| --- | --- | --- |
| `[2, 5, 3]` | 7 | `Some((0, 1))` |
| `[]` | 7 | `None` |
| `[4]` | 8 | `None` |
| `[4, 4]` | 8 | `Some((0, 1))` |
| `[2, 5]` | 6 | `None` |

3. **Start with the most direct method.** Try every candidate pair one by one. This is called **brute force**. Once you pick an index `left`, only try the `right` positions after it. That keeps you from using one piece twice, and from trying the same pair again in reverse.
4. **Look for work you can skip.** Say you pick up the cape, which weighs 5, and the target is 7. The other piece can only weigh 2. If you remember the weights you've already seen, you may be able to skip comparing pair by pair. The next lesson turns that idea into code.
5. **Run tests.** Turn the steps into a function, and let lesson 06's `assert_eq!` check the real return value against the expected ones from step 2. After you shorten an example or improve the method, run it again.

---

## Read Big-O from the number of comparisons

Call the number of pieces of gear `n`. When you sweep the list, count how many pieces you visited. When you check pairs, count how many pairs of weights you checked. In the worst case, such as when there's no answer, the first piece can pair with the `n - 1` pieces to its right, the second with `n - 2`, and so on down to 1. Each pair is checked only once, so the total is `n × (n - 1) ÷ 2`.

| Pieces of gear n | One sweep | A sweep forward and another back | Check all pairs |
| --- | --- | --- | --- |
| 4 | 4 | 8 | 6 |
| 8 | 8 | 16 | 28 |
| 16 | 16 | 32 | 120 |

**Big-O** describes the fastest rate at which the cost can grow as the data gets bigger. Here we estimate using the worst case, keep the fastest-growing part, and drop fixed multipliers and the smaller terms. One sweep is `O(n)`. One sweep followed by another is still `O(n)`. Checking pairs is `O(n²)`: double the data, and the pair count roughly quadruples. Reading the first slot once takes a fixed, capped amount of work, written `O(1)`.

You can count **extra space** too, which is how much additional scratch space the work needs. Comparing pairs keeps only two positions and the number being calculated, so no matter how much gear there is, it needs just a few fixed slots. That's `O(1)` extra space. Here, the original list and the returned answer are counted separately.

> ⚠️ Intuition trap
>
> When you see two loops, first look at when the second one runs. A forward-and-back sweep is 4 + 4, while comparing pairs is 3 + 2 + 1. Big-O describes how the number of steps trends as the data grows. Different computers can take different numbers of seconds to run the same steps.

---

## Compare pairs to find the original indexes

[LeetCode 1 · Two Sum](https://leetcode.com/problems/two-sum/) also asks which two slots hold integers that add up to the target, and wants the two original indexes back. The site always gives data with exactly one answer. The answer is returned as a `Vec<i32>`, and the two indexes can come in either order. The game version has to allow for no match, so it returns an `Option<(usize, usize)>` first. The two positions in the parentheses travel together in one value. Before adding, use `i64::from` to turn each `i32` into a wider integer, so the sum of two `i32` values always fits.

Look for 9 in `[2, 5, 3, 4]`. Fix `left`, try `right` all the way to the end, and only then move to the next `left`.

| left | right | Weight sum | Next step |
| --- | --- | --- | --- |
| 0 | 1 | 7 | Keep moving right |
| 0 | 2 | 5 | Keep moving right |
| 0 | 3 | 6 | Move the left index |
| 1 | 2 | 8 | Keep moving right |
| 1 | 3 | 9 | Return `(1, 3)` |

To fit the site's format, you can use `i32::try_from` to convert an index into an `i32`. It hands back lesson 16's `Result`: `Ok` if the number fits, `Err` if it doesn't. The code below uses `.ok()` to turn those two outcomes into `Some` and `None`. In a function that returns an `Option`, `?` returns `None` early when it meets a `None`. `and_then` chains the two steps together, so `answer_positions` only gets called when a pair was found. If no pair is found or a conversion fails, this standalone example returns an empty list. It uses `usize::MAX`, the largest value that type can hold, to check that a failed conversion is handled.

```rust
fn find_pair(weights: &[i32], target: i32) -> Option<(usize, usize)> {
    for left in 0..weights.len() {
        for right in left + 1..weights.len() {
            let sum = i64::from(weights[left]) + i64::from(weights[right]);
            if sum == i64::from(target) {
                return Some((left, right));
            }
        }
    }
    None
}

fn answer_positions(pair: (usize, usize)) -> Option<Vec<i32>> {
    let (left, right) = pair;
    Some(vec![i32::try_from(left).ok()?, i32::try_from(right).ok()?])
}

struct Solution;

impl Solution {
    pub fn two_sum(nums: Vec<i32>, target: i32) -> Vec<i32> {
        match find_pair(&nums, target).and_then(answer_positions) {
            Some(positions) => positions,
            None => vec![],
        }
    }
}

fn main() {
    assert_eq!(Solution::two_sum(vec![2, 5, 3, 4], 9), vec![1, 3]);
    assert_eq!(find_pair(&[4, 4], 8), Some((0, 1)));
    assert_eq!(find_pair(&[4], 8), None);
    assert_eq!(answer_positions((0, usize::MAX)), None);
    println!("Pairing and index conversion passed");
}
```

The worst-case time is still `O(n²)`. The two positions and the temporary number each have a fixed upper limit, so the extra space is `O(1)`.

---

## Try it yourself

Finish `find_pair` for the weighing gate. First write down an example where two pieces of gear weigh the same, then use two loops to compare pair by pair. Try left indexes from smallest to largest, and under the same left index, try right indexes from smallest to largest. Return the first pair that works. Remember to convert the weights to `i64` before adding. Press **Ctrl+R** to check a case with an answer, one with none, and the smallest lists.

```exercise
fn find_pair(weights: &[i32], target: i32) -> Option<(usize, usize)> {
    todo!()
}
```

```check
fn main() {
    assert_eq!(find_pair(&[], 8), None);
    assert_eq!(find_pair(&[4], 8), None);
    assert_eq!(find_pair(&[4, 4], 8), Some((0, 1)));
    assert_eq!(find_pair(&[2, 5, 3, 4], 9), Some((1, 3)));
    assert_eq!(find_pair(&[6, 2], 7), None);
    assert_eq!(find_pair(&[2, 3, 2, 3], 5), Some((0, 1)));
    assert_eq!(find_pair(&[i32::MAX, 1, 0], 1), Some((1, 2)));
}
```

```solution
fn find_pair(weights: &[i32], target: i32) -> Option<(usize, usize)> {
    for left in 0..weights.len() {
        for right in left + 1..weights.len() {
            let sum = i64::from(weights[left]) + i64::from(weights[right]);
            if sum == i64::from(target) {
                return Some((left, right));
            }
        }
    }
    None
}
```

Use the loops and assertions from lessons 05 and 06 to write three examples for [LeetCode 217 · Contains Duplicate](https://leetcode.com/problems/contains-duplicate/). This time the question is only whether any two slots hold the same value. Compare pair by pair first. The next lesson rewrites it to sweep just once.
