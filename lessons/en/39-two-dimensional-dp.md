## Pick the highest defense within the weight limit

Capybara has to cross a narrow bridge, and the most total gear weight it can carry is 6. The Hot-Spring Towel Cape weighs 5 with 8 defense, the Soakgrass Ring weighs 2 with 4 defense, and the Ice Bath Hat weighs 3 with 5 defense. There's only one of each piece, so you can take it or leave it on the shore.

The last lesson only looked up the table by target weight, because any cell could take the same material again. This time each piece can be taken only once, so you also have to track how many pieces you've already considered. `best[i][c]` is the highest defense you can get by choosing from the **first `i` pieces** with a total weight of at most capacity `c`. The rows count pieces and the columns count capacity. That takes two indexes, so it's **two-dimensional dynamic programming**.

The equal-split problem asks whether a set of positive integers can be split into two piles with the same sum. If the total is odd, you can't split it evenly. If the total is even, use each number as both a weight and a score, and set the capacity to half the total. If the best score lands exactly on the capacity, the chosen weight is half, and the other pile left behind weighs the same. [LeetCode 416 · Partition Equal Subset Sum](https://leetcode.com/problems/partition-equal-subset-sum/)

---

## Taking or skipping both look at the row above

With no gear to choose from, the defense is 0 everywhere. Each time you add one more piece you can choose, build the new row from the previous row.

- If you skip this piece, copy the defense from the previous row at the same capacity.
- If it fits, also try taking it. Subtract this piece's weight, look up the remaining capacity in the previous row, and add this piece's defense back.
- Keep the larger of the two results.

| Gear available | Limit 0 | Limit 1 | Limit 2 | Limit 3 | Limit 4 | Limit 5 | Limit 6 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| none | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| add Towel Cape (5, 8) | 0 | 0 | 0 | 0 | 0 | 8 | 8 |
| add Soakgrass Ring (2, 4) | 0 | 0 | 4 | 4 | 4 | 8 | 8 |
| add Ice Bath Hat (3, 5) | 0 | 0 | 4 | 5 | 5 | 9 | 9 |

For the last cell, if you skip the Ice Bath Hat, copy the 8 from capacity 6 in the previous row. If you take the Ice Bath Hat, the remaining capacity is 3, the previous row has 4 defense there, and adding the hat's 5 gives 9. The Soakgrass Ring and Ice Bath Hat weigh 5 together, and leaving one unit of capacity empty is still the strongest choice.

> ⚠️ Intuition trap
>
> When working out capacity 4 in the Soakgrass Ring row, if you take the Soakgrass Ring and then read capacity 2 from the same row, you'd count the same ring twice. Always read the previous row, since it only covers the gear before this piece.

---

## Each row adds one more candidate

The list uses `(weight, defense)` for each piece of gear. The table has "number of pieces plus one" rows, because the first 0 pieces get a row too. `gear[i - 1]` is the newest piece being considered among the first `i`.

```rust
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

fn main() {
    let gear = [(5, 8), (2, 4), (3, 5)];
    assert_eq!(best_defense(&gear, 6), 9);

    // Split 2, 3, 5 into two equal piles. The total is 10, so the capacity is 5.
    let weights_as_scores = [(2, 2), (3, 3), (5, 5)];
    assert_eq!(best_defense(&weights_as_scores, 5), 5);
    println!("The Soakgrass Ring and Ice Bath Hat weigh 5 together, for 9 defense");
}
```

With `n` pieces of gear and weight limit `W`, you build `(n + 1) × (W + 1)` cells in all, and each cell does a fixed number of reads and writes. Both the time and the extra space are `O((n + 1)(W + 1))`. If you only want the final score, you can throw away the older rows once the new row is done, and keep just two neighboring rows.

---

## Two indexes can also count along two texts

Suppose you want the letters that two pieces of text can keep together in their original order. You may skip letters, so the kept letters don't have to be next to each other. Such a kept result is called a **subsequence**. The problem asks you to return the length of the longest subsequence the two texts have in common. [LeetCode 1143 · Longest Common Subsequence](https://leetcode.com/problems/longest-common-subsequence/)

Now the rows are the first few letters of the first text, and the columns are the first few letters of the second text. If either text takes 0 letters, the common length is 0. If the last letters on both sides match, you can attach that letter after the answer from the upper-left cell, adding 1 to the length. If they differ, skip the last letter of the first text or of the second text, and compare the cell above and the cell to the left.

| Prefix taken | empty | c | co | cot |
| --- | --- | --- | --- | --- |
| empty | 0 | 0 | 0 | 0 |
| h | 0 | 0 | 0 | 0 |
| ho | 0 | 0 | 1 | 1 |
| hot | 0 | 0 | 1 | 2 |

"hot" and "cot" can both keep "ot". In this table, both indexes are text lengths, while in the gear table the two indexes were the number of pieces and the capacity. If you define each cell in one sentence first, you can tell which smaller answers to read.

---

## Try it yourself

Finish `best_defense`. Every piece of gear has a positive integer weight and a non-negative defense. Even if two entries have the same values, as long as they're two different entries in the list, each can be taken once. Return the highest defense you can get within the weight limit. Press **Ctrl+R** to check zero capacity, different pieces with the same weight, taking each piece only once, and a best combination that doesn't fill the limit.

```exercise
fn best_defense(gear: &[(usize, usize)], limit: usize) -> usize {
    todo!()
}
```

```check
fn main() {
    assert_eq!(best_defense(&[], 8), 0);
    assert_eq!(best_defense(&[(1, 9)], 0), 0);
    assert_eq!(best_defense(&[(2, 4), (2, 4), (4, 7)], 4), 8);
    assert_eq!(best_defense(&[(2, 4)], 4), 4);
    assert_eq!(best_defense(&[(5, 8), (2, 4), (3, 5)], 6), 9);
    assert_eq!(best_defense(&[(5, 20), (1, 0)], 4), 0);
}
```

```solution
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
```
