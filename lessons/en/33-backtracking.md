## Try one outfit, then take it back

Capybara has a main-hand slot and an off-hand slot. The backpack holds one Orange Dart, one Soak Shield, and one Grass Fan. One item can fill only one slot, and swapping the two hands counts as a different outfit. Using lesson 28's recursion, you pick one slot at a time, try one choice, and once every follow-up outfit has been tried, you take the choice back. That technique is called **backtracking**.

`path` records which items are chosen this time, and `used` records, by index, which items are already in a slot. Below, the numbers 2, 5, and 3 stand in for item names. Start with the Orange Dart, 2, and watch how the off-hand moves on to the next item.

| Action | path | Items in use |
| --- | --- | --- |
| Put 2 in the main hand | `[2]` | 2 |
| Put 5 in the off-hand, record the result | `[2, 5]` | 2, 5 |
| Take back 5 | `[2]` | 2 |
| Put 3 in the off-hand, record the result | `[2, 3]` | 2, 3 |
| Take back 3; main hand 2 is fully explored | `[2]` | 2 |
| Take back 2, ready to change the main hand | `[]` | none |

> ⚠️ Intuition trap
>
> When a recursive call returns, the `&mut` it borrowed comes back to you, but the list still keeps every change that was made. Calling `path.pop()` alone isn't enough. You also have to set that item's `used[index]` back to `false`, so the next path is allowed to use it.

---

## Choose, explore, take back

[LeetCode 46 · Permutations](https://leetcode.com/problems/permutations/) gives you a set of distinct numbers and asks for every way to arrange all of them. The two-slot game only fills two spots. To turn it into the full permutation problem, set the number of slots to the number of values. When `path.len() == slots`, this path is full, so `clone()` a copy into the results and go back to the previous slot to keep trying.

```rust
fn explore(items: &[i32], slots: usize, path: &mut Vec<i32>,
           used: &mut [bool], result: &mut Vec<Vec<i32>>) {
    if path.len() == slots {
        result.push(path.clone());
        return;
    }

    for index in 0..items.len() {
        if used[index] {
            continue;
        }
        used[index] = true;
        path.push(items[index]);

        explore(items, slots, path, used, result);

        path.pop();
        used[index] = false;
    }
}

fn arrangements(items: &[i32], slots: usize) -> Vec<Vec<i32>> {
    let mut result = Vec::new();
    let mut path = Vec::new();
    let mut used = vec![false; items.len()];
    explore(items, slots, &mut path, &mut used, &mut result);
    result
}

fn main() {
    assert_eq!(arrangements(&[2, 5, 3], 2),
               vec![vec![2, 5], vec![2, 3], vec![5, 2],
                    vec![5, 3], vec![3, 2], vec![3, 5]]);
    assert_eq!(arrangements(&[2, 5, 3], 3).len(), 6);
    println!("Outfit order check passed");
}
```

With `n` items and two slots, the first slot has `n` choices and the second has `n - 1`. The first level has `n` branches, and each one scans `n` indexes. Saving a two-slot result copies only two items, so the time is `O(n²)`. When you fill all `n` slots, the number of choices goes `n`, `n - 1`, and so on down to 1. Multiplying them gives `n!`, called a factorial. Each result copies `n` entries. The last slot has `n!` calls, and each slot before it has at most half as many. Every step toward the start has at least half as many calls, so all the unfinished calls together number fewer than `2 × n!`. Each call scans at most `n` indexes, so the total time is `O(n × n!)`. Leaving the results aside, in both cases `used`, the current path, and the pending calls together take `O(n)` space.

---

## Try it yourself

Finish `qualifying_pairs`. The backpack is a row of power values, and the two slots must hold items with different indexes. Use backtracking to fill the main hand and the off-hand, and record a result only when the two powers add up to at least `target`. Return each pair of indexes, trying each slot in increasing input-index order. Even if two items have the same power, they are still different items. Convert both `i32` values to the `i64` from lesson 03 before adding, so the total power can't overflow `i32`. Press **Ctrl+R** to check no solution, different candidate orders, equal powers, and a later branch reusing an item from earlier.

```exercise
fn qualifying_pairs(power: &[i32], target: i64) -> Vec<Vec<usize>> {
    todo!()
}
```

```check
fn main() {
    assert_eq!(qualifying_pairs(&[], 0), Vec::<Vec<usize>>::new());
    assert_eq!(qualifying_pairs(&[9], 9), Vec::<Vec<usize>>::new());
    assert_eq!(qualifying_pairs(&[2, 5, 3], 10), Vec::<Vec<usize>>::new());
    assert_eq!(qualifying_pairs(&[2, 5, 3], 7),
               vec![vec![0, 1], vec![1, 0], vec![1, 2], vec![2, 1]]);
    assert_eq!(qualifying_pairs(&[5, 3, 2], 7),
               vec![vec![0, 1], vec![0, 2], vec![1, 0], vec![2, 0]]);
    assert_eq!(qualifying_pairs(&[4, 4], 8), vec![vec![0, 1], vec![1, 0]]);
    assert_eq!(qualifying_pairs(&[i32::MAX, i32::MAX], 4_294_967_294),
               vec![vec![0, 1], vec![1, 0]]);
}
```

```solution
fn explore(power: &[i32], target: i64, path: &mut Vec<usize>,
           used: &mut [bool], result: &mut Vec<Vec<usize>>) {
    if path.len() == 2 {
        let total = i64::from(power[path[0]]) + i64::from(power[path[1]]);
        if total >= target {
            result.push(path.clone());
        }
        return;
    }

    for index in 0..power.len() {
        if used[index] {
            continue;
        }
        used[index] = true;
        path.push(index);

        explore(power, target, path, used, result);

        path.pop();
        used[index] = false;
    }
}

fn qualifying_pairs(power: &[i32], target: i64) -> Vec<Vec<usize>> {
    let mut result = Vec::new();
    let mut path = Vec::new();
    let mut used = vec![false; power.len()];
    explore(power, target, &mut path, &mut used, &mut result);
    result
}
```

[LeetCode 39 · Combination Sum](https://leetcode.com/problems/combination-sum/) lets you pick the same number more than once and asks for the combinations that add up exactly. [LeetCode 78 · Subsets](https://leetcode.com/problems/subsets/) tries picking or skipping each item and lists every selection. [LeetCode 79 · Word Search](https://leetcode.com/problems/word-search/) tries to spell a word by walking through neighboring cells, using each cell at most once on any one path.
