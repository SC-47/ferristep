## Use one small answer again and again

Capybara is practicing hopping up the hot-spring steps. Each hop can cover one step or two. To count the ways to reach step 4, look at the last hop first. It starts from step 3 or step 2. If you know how many ways there are to reach each of those two steps, you can add them up to get the answer. Standing on step 0 counts as one way, which is not having hopped yet.

The stair-climbing problem asks how many ways there are to reach a given step. Use `ways[i]` for the number of ways to reach step `i`. Fill in the smallest answers first, then keep filling in order. [LeetCode 70 · Climbing Stairs](https://leetcode.com/problems/climbing-stairs/)

| Step | How to work it out | Ways |
| --- | --- | --- |
| 0 | stay where you are | 1 |
| 1 | hop one step from 0 | 1 |
| 2 | hop from 1 or from 0 | 2 |
| 3 | use the answers for steps 2 and 1 | 3 |
| 4 | use the answers for steps 3 and 2 | 5 |

The answer for step 2 got used twice. Saving small answers you'll need again and again, and using them to solve bigger problems, is called **dynamic programming (DP)**. First say clearly what each cell stands for, then decide the starting values and the order to fill the table. This table uses just one index, the step number, so it's **one-dimensional**. To work out `n` steps, each step takes a fixed number of operations, so both the time and the table space grow linearly with `n`, which is `O(n)`.

---

## Reach the upgrade weight with as few materials as possible

Capybara wants to add a layer of protection to the Hot-Spring Towel Cape. The blacksmith has three upgrade materials: Grass Fluff, Orange Peel, and Hot Stone, weighing 1, 3, and 4, and you can take as many of each as you like. To reach a weight of exactly 6, you want to know the fewest pieces needed. With coin denominations and a target amount, it's the question of the fewest coins. When it can't be done, the coin problem returns `-1`, and the game uses `None`. [LeetCode 322 · Coin Change](https://leetcode.com/problems/coin-change/)

Let `best[w]` be the fewest pieces to reach weight `w`. Weight 0 needs 0 pieces, recorded as `Some(0)`. If the last piece weighs 3, the materials before it must add up to `w - 3`. If that cell has an answer, add 1 to it to get a candidate. Try every material that fits as the last piece, and keep the smallest. Every material weighs more than 0, so when you fill in order of increasing weight, the cells you need are already worked out.

| Weight | Last piece is 1 | Last piece is 3 | Last piece is 4 | Fewest pieces |
| --- | --- | --- | --- | --- |
| 0 | — | — | — | 0 |
| 1 | 1 | — | — | 1 |
| 2 | 2 | — | — | 2 |
| 3 | 3 | 1 | — | 1 |
| 4 | 2 | 2 | 1 | 1 |
| 5 | 2 | 3 | 2 | 2 |
| 6 | 3 | 2 | 3 | 2 |

> ⚠️ Intuition trap
>
> If you take the heaviest piece, 4, first, all that's left is 1 and 1, three pieces in all. Two pieces of 3 is better. Weight 0 can be made with 0 pieces. If the only material weighs 3, then weight 1 can't be reached, and the table should hold `None` there.

---

## Fill the next cell from a smaller weight

A cell holding `None` can't offer a candidate. If the old answer has a value, `old.min(candidate)` returns the smaller of the two numbers.

```rust
fn fewest_materials(weights: &[usize], target: usize) -> Option<usize> {
    let mut best: Vec<Option<usize>> = vec![None; target + 1];
    best[0] = Some(0);

    for total in 1..=target {
        for &weight in weights {
            if weight > total {
                continue;
            }
            if let Some(previous) = best[total - weight] {
                let candidate = previous + 1;
                best[total] = Some(match best[total] {
                    Some(old) => old.min(candidate),
                    None => candidate,
                });
            }
        }
    }
    best[target]
}

fn main() {
    assert_eq!(fewest_materials(&[1, 3, 4], 6), Some(2));
    assert_eq!(fewest_materials(&[3], 1), None);
    assert_eq!(fewest_materials(&[3], 0), Some(0));
    println!("Two Orange Peels make exactly weight 6");
}
```

With target weight `W` and `k` kinds of material, you first prepare `W + 1` cells, then try at most `k` materials for each positive weight, so the time is `O(1 + W + Wk)`. You only need this one table, so the extra space is `O(W + 1)`. If you double the target weight, even with the same kinds of material, the number of cells to fill nearly doubles too.

---

## Try it yourself

Finish `fewest_materials`. Every material's weight is a positive integer, and you can take as many pieces as you like. Return the fewest pieces that add up to exactly `target`. If it can't be made, return `None`. Press **Ctrl+R** to check a target of zero, no materials, an unreachable weight, and a case where using the heaviest material costs an extra piece.

```exercise
fn fewest_materials(weights: &[usize], target: usize) -> Option<usize> {
    todo!()
}
```

```check
fn main() {
    assert_eq!(fewest_materials(&[], 0), Some(0));
    assert_eq!(fewest_materials(&[], 7), None);
    assert_eq!(fewest_materials(&[2, 4], 7), None);
    assert_eq!(fewest_materials(&[4, 3, 1], 6), Some(2));
    assert_eq!(fewest_materials(&[2, 4, 2], 6), Some(2));
    assert_eq!(fewest_materials(&[7, 5], 5), Some(1));
    assert_eq!(fewest_materials(&[7, 5], 3), None);
}
```

```solution
fn fewest_materials(weights: &[usize], target: usize) -> Option<usize> {
    let mut best: Vec<Option<usize>> = vec![None; target + 1];
    best[0] = Some(0);

    for total in 1..=target {
        for &weight in weights {
            if weight > total {
                continue;
            }
            if let Some(previous) = best[total - weight] {
                let candidate = previous + 1;
                best[total] = Some(match best[total] {
                    Some(old) => old.min(candidate),
                    None => candidate,
                });
            }
        }
    }
    best[target]
}
```
