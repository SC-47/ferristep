## Which day finally brings a higher closing price?

Capybara is keeping a price log for the Meadow Shop. For each day, fill in "how many days until the first higher closing price," and put 0 if there isn't one. Using lesson 21's approach, you could search to the right again from every day. This time, flip the direction of thinking: each time you read a new day's price, see which of the days still waiting it can answer.

Use lesson 25's stack to keep the **day indexes** that are still waiting. As long as the new price is higher than the day at the end of the stack, pop that day and subtract the two indexes, then check the next one at the end. Once the price at the end is greater than or equal to today's, push today on. The end holds the lowest price among the days still waiting, so if even that day can't find a higher price, the days underneath can't either.

That way, walking from the bottom of the stack to the end, prices only go down or stay level. Keeping a stack in some size order like this is called a **monotonic stack**.

> ⚠️ Intuition trap
>
> If today's price equals the one at the end, both days are still waiting. If you used "greater than or equal" as the condition for popping, you'd fill in the wrong answer the first time you met an equal price.

---

## One day can finish several waits

[LeetCode 739 · Daily Temperatures](https://leetcode.com/problems/daily-temperatures/) swaps prices for daily temperatures. Each day you report how long until the first warmer day, and keep 0 if no warmer day ever comes.

Walk through the prices `[8, 5, 5, 6, 9, 7]` once. You store positions so that you can work out how many days apart two days are when you find an answer. In the table, the end of the stack is on the right.

| Day index | Closing price | Days filled in this time | Day indexes still waiting |
| --- | --- | --- | --- |
| 0 | 8 | — | 0 |
| 1 | 5 | — | 0, 1 |
| 2 | 5 | — | 0, 1, 2 |
| 3 | 6 | Day 2 waits 1, day 1 waits 2 | 0, 3 |
| 4 | 9 | Day 3 waits 1, day 0 waits 4 | 4 |
| 5 | 7 | — | 4, 5 |

Once a day's wait is filled in, pop that day. Even if a new high comes later, it won't overwrite the number of days until that first higher price. At the end, indexes 4 and 5 are still waiting, and both of their answers are 0.

---

## Use the end of the stack to clear waits one by one

`last()` borrows a look at the entry at the end, and returns `None` for an empty stack. Like lesson 22's `if let`, `while let Some(...)` only goes into the braces when there's a value, and it takes another look at the end on every round. `Some(&earlier)` copies the borrowed index into a number you can use directly. You can first build an answer list that's all 0 with `vec![0; prices.len()]`, and later change only the slots where you've worked out an answer.

```rust
fn days_until_higher(prices: &[i32]) -> Vec<usize> {
    let mut waits = vec![0; prices.len()];
    let mut pending: Vec<usize> = Vec::new();
    for today in 0..prices.len() {
        while let Some(&earlier) = pending.last() {
            if prices[today] <= prices[earlier] {
                break;
            }
            pending.pop();
            waits[earlier] = today - earlier;
        }
        pending.push(today);
    }
    waits
}

fn main() {
    let waits = days_until_higher(&[8, 5, 5, 6, 9, 7]);
    assert_eq!(waits, vec![4, 2, 1, 1, 0, 0]);
    println!("{waits:?}");
}
```

Each day is pushed at most once and popped at most once, and each new day does at most one more comparison that stops because the price isn't high enough. Even with an inner and an outer loop, the total time is `O(n)`. If prices keep falling, the stack fills up with all `n` days, so the extra space, counting the answer separately, is `O(n)`. When you hand the result to the site, you can convert the waiting days to the `i32` the problem asks for using lesson 21's method.

---

## Try it yourself

Finish `days_until_higher`. Let the stack hold day indexes, and as long as today's price is high enough, keep clearing waits from the end. Press **Ctrl+R** to check equal prices, a run of falling prices, one day clearing several waits, and very short lists.

```exercise
fn days_until_higher(prices: &[i32]) -> Vec<usize> {
    todo!()
}
```

```check
fn main() {
    assert_eq!(days_until_higher(&[]), Vec::<usize>::new());
    assert_eq!(days_until_higher(&[4]), vec![0]);
    assert_eq!(days_until_higher(&[9, 7, 5]), vec![0, 0, 0]);
    assert_eq!(days_until_higher(&[5, 5, 5]), vec![0, 0, 0]);
    assert_eq!(days_until_higher(&[4, 4, 4, 6]), vec![3, 2, 1, 0]);
    assert_eq!(days_until_higher(&[8, 5, 5, 6, 9, 7]), vec![4, 2, 1, 1, 0, 0]);
    assert_eq!(days_until_higher(&[1, 2, 3]), vec![1, 1, 0]);
}
```

```solution
fn days_until_higher(prices: &[i32]) -> Vec<usize> {
    let mut waits = vec![0; prices.len()];
    let mut pending: Vec<usize> = Vec::new();
    for today in 0..prices.len() {
        while let Some(&earlier) = pending.last() {
            if prices[today] <= prices[earlier] {
                break;
            }
            pending.pop();
            waits[earlier] = today - earlier;
        }
        pending.push(today);
    }
    waits
}
```

For a stretch goal, [LeetCode 84 · Largest Rectangle in Histogram](https://leetcode.com/problems/largest-rectangle-in-histogram/) swaps in a row of bars of different heights, and you look for the largest rectangle that can span adjacent bars. First think about which heights can no longer extend to the right when you meet a shorter bar. [LeetCode 42 · Trapping Rain Water](https://leetcode.com/problems/trapping-rain-water/) asks how much water can sit between the bars after it rains. Draw three bars first, and see which two sides limit the water level in the dip.
