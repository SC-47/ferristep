## Pick gear from both ends of the scale

Capybara puts the Orange Dart and the cape on the weighing rack at the hot-spring warehouse. The gear is already sorted from light to heavy. To pick the two pieces that push the lift platform down by exactly the right amount, look at the lightest piece and the heaviest piece first. These two moving positions are called **two pointers**. Here, a pointer is just an index.

- **The sum is too light.** The left piece isn't enough even when paired with the heaviest piece on the right, so it can't be enough with anything in the middle either. Rule out the left piece, and move the left position one slot right.
- **The sum is too heavy.** The right piece is already too heavy even when paired with the lightest piece on the left, so it's too heavy with anything in the middle too. Rule out the right piece, and move the right position one slot left.
- **Just right.** Return those two slots. When the two positions meet, only one piece is left, so stop.

> ⚠️ Intuition trap
>
> With `[1, 4, 5, 9]` and a target of 13, you first compare 1 + 9, and only the 1 can be ruled out. If you moved both ends inward together, you'd throw away the 9, which pairs with 4. If the list isn't sorted, the two ends aren't necessarily the smallest and the largest, so you have no reason to rule out either end.

---

## Calculate once, rule out one end

[LeetCode 167 · Two Sum II - Input Array Is Sorted](https://leetcode.com/problems/two-sum-ii-input-array-is-sorted/) gives you integers already sorted from small to large. You find two different positions that add up to the target, and return them in ascending order, **counting from 1**. The problem promises exactly one answer and asks for fixed extra space. The game function below uses Rust's 0-based indexes and allows for no answer. To hand the result to the site, add 1 to both positions, then convert them to `i32` with lesson 21's method.

Look for 9 in `[1, 3, 4, 6, 10]`. The area between the two pointers always holds the gear that could still be part of an answer.

| Left index | Right index | Total weight | Action |
| --- | --- | --- | --- |
| 0 | 4 | 11 | Right end steps back to 3 |
| 0 | 3 | 7 | Left end steps forward to 1 |
| 1 | 3 | 9 | Return `(1, 3)` |

```rust
fn sorted_pair(weights: &[i32], target: i32) -> Option<(usize, usize)> {
    if weights.len() < 2 {
        return None;
    }
    let mut left = 0;
    let mut right = weights.len() - 1;
    while left < right {
        let sum = i64::from(weights[left]) + i64::from(weights[right]);
        if sum < i64::from(target) {
            left += 1;
        } else if sum > i64::from(target) {
            right -= 1;
        } else {
            return Some((left, right));
        }
    }
    None
}

fn main() {
    let pair = sorted_pair(&[1, 3, 4, 6, 10], 9);
    assert_eq!(pair, Some((1, 3)));
    if let Some((left, right)) = pair {
        println!("Counting from 1: {}, {}", left + 1, right + 1);
    }
}
```

It moves at most `n - 1` times, so the sweep takes `O(n)` time. It keeps only two indexes and a few numbers, so the extra space is `O(1)`. If the game first copies the weights from lesson 17's backpack to sort them, the copy takes another `O(n)` time and space. One common way to sort splits the list in half again and again, then merges the pieces back together layer by layer. Each layer scans at most all `n` entries, and the number of layers is about how many times you can halve the list, written `log n`. Together that's `O(n log n)` time. The extra space a sort needs depends on which method you use. Sorting also changes positions. If you need to report the original backpack indexes, record each original index alongside its weight before sorting, or use lesson 22's lookup-table approach instead.

---

## Try it yourself

Finish `sorted_pair` for a sorted list. If several answers exist at once, this game version returns the first one you meet while comparing from the two ends. With fewer than two pieces, return `None` right away, so an empty list never uses `0 - 1` as the right index. Press **Ctrl+R** to check which end moves inward, pairs of equal weight, and the case with no pair.

```exercise
fn sorted_pair(weights: &[i32], target: i32) -> Option<(usize, usize)> {
    todo!()
}
```

```check
fn main() {
    assert_eq!(sorted_pair(&[], 6), None);
    assert_eq!(sorted_pair(&[3], 6), None);
    assert_eq!(sorted_pair(&[3, 3], 6), Some((0, 1)));
    assert_eq!(sorted_pair(&[1, 4, 5, 9], 13), Some((1, 3)));
    assert_eq!(sorted_pair(&[1, 3, 4, 6, 10], 9), Some((1, 3)));
    assert_eq!(sorted_pair(&[1, 2, 3], 5), Some((1, 2)));
    assert_eq!(sorted_pair(&[1, 2, 3], 3), Some((0, 1)));
    assert_eq!(sorted_pair(&[1, 3, 5], 3), None);
}
```

```solution
fn sorted_pair(weights: &[i32], target: i32) -> Option<(usize, usize)> {
    if weights.len() < 2 {
        return None;
    }
    let mut left = 0;
    let mut right = weights.len() - 1;
    while left < right {
        let sum = i64::from(weights[left]) + i64::from(weights[right]);
        if sum < i64::from(target) {
            left += 1;
        } else if sum > i64::from(target) {
            right -= 1;
        } else {
            return Some((left, right));
        }
    }
    None
}
```

Try using the idea of moving in from both ends on [LeetCode 125 · Valid Palindrome](https://leetcode.com/problems/valid-palindrome/). First use lesson 11's ideas about characters to turn the problem's English letters to lowercase and keep only letters and digits. Then look at each pair from the two ends to see whether they match. What's different about what you learn before moving an end in this problem, compared with the total weight of the gear?
