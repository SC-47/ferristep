## Swap out just one closing price a day

Capybara is watching prices next to the Meadow Shop. The most recent closing prices are `[6, 9, 12, 3, 6]`. To find the average of the last three days, start with the first three entries. Move forward one day and you're still looking at three entries: the 6 moves out and the 3 moves in. A stretch of consecutive entries that you look at is called a **window**. When the window moves forward along the data, that's a **sliding window**.

| Window | Add and subtract | Sum | Average |
| --- | --- | --- | --- |
| 6, 9, 12 | Add the first three | 27 | 9 |
| 9, 12, 3 | Add 3, subtract 6 | 24 | 8 |
| 12, 3, 6 | Add 6, subtract 9 | 21 | 7 |

Keep the sum in an `i128`, a wider integer than `i64`, and only at the end convert it to lesson 03's `f64`, which can hold decimals, before dividing. Until the window is full, you only add. The first entry to subtract appears when the right index reaches `days`.

```rust
fn moving_average(prices: &[i32], days: usize) -> Vec<f64> {
    if days == 0 || days > prices.len() {
        return vec![];
    }
    let mut averages = Vec::new();
    let mut total = 0i128;
    for right in 0..prices.len() {
        total += i128::from(prices[right]);
        if right >= days {
            total -= i128::from(prices[right - days]);
        }
        if right + 1 >= days {
            averages.push(total as f64 / days as f64);
        }
    }
    averages
}

fn main() {
    println!("{:?}", moving_average(&[6, 9, 12, 3, 6], 3));
    assert_eq!(moving_average(&[2, 3], 2), vec![2.5]);
}
```

Averages may be rounded approximations. Each entry is added at most once and subtracted at most once, so the time is `O(n)`. The returned list is counted separately, and the extra space is just a few fixed numbers, so it's `O(1)`.

> ⚠️ Intuition trap
>
> Adding up the last three days from scratch every day also gives the right answer. But if you were looking at the last 100 days, you'd re-add 100 entries every day. You can update the sum by adding one entry and subtracting one. [LeetCode 239 · Sliding Window Maximum](https://leetcode.com/problems/sliding-window-maximum/) asks for the maximum of each window instead. When the old maximum leaves, adding and subtracting alone can't tell you the new maximum. Try re-searching every window on a small example first, and come back to improve it in lesson 30.

---

## When a material repeats, shrink the left side until it's clean

In your side-scrolling game, Capybara wants to know the longest stretch of different materials picked up in a row. Write grass, stone, and orange as `g`, `s`, and `o`. In the record `gsso`, when the second `s` is added, moving the left side past the `g` still leaves two `s` values, so it also has to move past the first `s`. Each time the right side adds one entry, the left side might move zero times, once, or several times. That's a window whose length can change.

[LeetCode 3 · Longest Substring Without Repeating Characters](https://leetcode.com/problems/longest-substring-without-repeating-characters/) also asks how many adjacent characters you can take at most with no repeats. First use lesson 18's `HashMap` to record how many of each character are in the window. Adding one character can only make that character itself repeat, so keep subtracting counts from the left until that character appears just once, and only then record the longest length.

| Added | Left side moves past | In the window | Longest |
| --- | --- | --- | --- |
| g | — | g | 1 |
| s | — | gs | 2 |
| s | g, s | s | 2 |
| o | — | so | 2 |

---

## Track the characters with left and right indexes

The example below uses lesson 11's small **ASCII** case, where every character is exactly one byte. `as_bytes()` borrows a byte slice of the string. To compare by Unicode characters, first use `text.chars().collect()` to gather a `Vec<char>`, then follow the same steps using the characters' indexes. For example, 🌿 is a single character, but it takes several bytes. `counts[&item]` reads a slot whose key already exists. The program adds that slot first, then looks it up.

```rust
use std::collections::HashMap;

fn longest_unique_ascii(text: &str) -> usize {
    let items = text.as_bytes();
    let mut counts = HashMap::new();
    let mut left = 0;
    let mut best = 0;
    for (right, item) in items.iter().enumerate() {
        let item = *item;
        *counts.entry(item).or_insert(0) += 1;
        while counts[&item] > 1 {
            let old = items[left];
            *counts.entry(old).or_insert(0) -= 1;
            left += 1;
        }
        let length = right - left + 1;
        if length > best {
            best = length;
        }
    }
    best
}

fn main() {
    assert_eq!(longest_unique_ascii("gsso"), 2);
    println!("{}", longest_unique_ascii("gssog"));
}
```

The left and right positions only ever move forward, and each value enters and leaves the window at most once, so the expected total time is `O(n)`. The table keeps the `d` kinds of characters it has passed, and even once a kind is used up it stays at 0, so the extra space is `O(d)`. The Unicode version's list of characters takes another `O(n)` space.

Try using the window counts on [LeetCode 567 · Permutation in String](https://leetcode.com/problems/permutation-in-string/). The window length is fixed to the length of the first string, and the question is whether some window in the second string has exactly the same character counts as the first. [LeetCode 121 · Best Time to Buy and Sell Stock](https://leetcode.com/problems/best-time-to-buy-and-sell-stock/) has just one buy and one sell, with the buy first. At each possible selling day, use "the lowest price so far" to work out the profit, then update the lowest price. Remember the largest profit across all days, and return 0 if you never make money. Try `[6, 9, 3, 8]`: which buying price should the selling price of 8 be compared with?

---

## Try it yourself | Moving average

Finish the fixed-length `moving_average`. For 0 days or not enough data, return an empty list. Update the sum on each move, and keep using `f64` for the average. Press **Ctrl+R** to check the first window, an old value leaving, and a case with only one window.

```exercise
fn moving_average(prices: &[i32], days: usize) -> Vec<f64> {
    todo!()
}
```

```check
fn main() {
    assert_eq!(moving_average(&[6, 9, 12, 3, 6], 3), vec![9.0, 8.0, 7.0]);
    assert_eq!(moving_average(&[2, 3], 2), vec![2.5]);
    assert_eq!(moving_average(&[9, 2], 1), vec![9.0, 2.0]);
    assert_eq!(moving_average(&[], 1), Vec::<f64>::new());
    assert_eq!(moving_average(&[1, 2], 3), Vec::<f64>::new());
    assert_eq!(moving_average(&[1], 0), Vec::<f64>::new());
}
```

```solution
fn moving_average(prices: &[i32], days: usize) -> Vec<f64> {
    if days == 0 || days > prices.len() {
        return vec![];
    }
    let mut averages = Vec::new();
    let mut total = 0i128;
    for right in 0..prices.len() {
        total += i128::from(prices[right]);
        if right >= days {
            total -= i128::from(prices[right - days]);
        }
        if right + 1 >= days {
            averages.push(total as f64 / days as f64);
        }
    }
    averages
}
```

---

## Try it yourself

Work out the longest stretch of materials picked up with no repeats. This time a material code can be an emoji like 🌿 or 🪨, and `items` has already been gathered into a list by character. At each step, add the right end first, then keep subtracting from the left until the new material is no longer a repeat, and only then update the longest length. Press **Ctrl+R** to check an empty string, back-to-back repeats, and data that shrinks the window several times.

```exercise
use std::collections::HashMap;

fn longest_unique(text: &str) -> usize {
    let items: Vec<char> = text.chars().collect();
    todo!()
}
```

```check
fn main() {
    assert_eq!(longest_unique(""), 0);
    assert_eq!(longest_unique("🌿"), 1);
    assert_eq!(longest_unique("🌿🌿🌿"), 1);
    assert_eq!(longest_unique("🌿🪨🪨🍊"), 2);
    assert_eq!(longest_unique("🌿🪨🪨🍊🌿"), 3);
    assert_eq!(longest_unique("🌿🪨🍊🪨🌿🍃"), 4);
    assert_eq!(longest_unique("🌿🪨🍊🌿"), 3);
}
```

```solution
use std::collections::HashMap;

fn longest_unique(text: &str) -> usize {
    let items: Vec<char> = text.chars().collect();
    let mut counts = HashMap::new();
    let mut left = 0;
    let mut best = 0;
    for (right, item) in items.iter().enumerate() {
        let item = *item;
        *counts.entry(item).or_insert(0) += 1;
        while counts[&item] > 1 {
            let old = items[left];
            *counts.entry(old).or_insert(0) -= 1;
            left += 1;
        }
        let length = right - left + 1;
        if length > best {
            best = length;
        }
    }
    best
}
```
