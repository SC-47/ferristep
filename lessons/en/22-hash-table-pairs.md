## Ask the backpack how many kilograms are missing

Capybara needs two pieces of gear that weigh 9 in total for the hot-spring ferry. The moment Capybara picks up the Lazy Lily Cape, which weighs 4, you know the other piece has to weigh 5. The last lesson tried pairs one by one. This time, use lesson 18's `HashMap` as a **hash table**, with the weight as the key and the position as the value, and remember only the gear you've already seen on the left. Each time, subtract the current weight from the target to work out how much is still missing, then look that number up in the table.

If you don't find it, use `entry(weight).or_insert(index)` to remember the first position where this weight appeared. If you write first and look up afterward, an item that weighs exactly half the target could pair up with itself.

> ⚠️ Intuition trap
>
> The target is 8 and the list is just `[4]`. When you look up first, the table is empty, so there's no partner. Only when another piece weighing 4 shows up do you have two different positions that can form a pair.

---

## Found it, so hand back two positions

[LeetCode 1 · Two Sum](https://leetcode.com/problems/two-sum/) needs two original indexes. The game version sweeps from left to right and **picks the earliest right position that can form a pair**. If that position has several partners on the left, it picks the one that appeared first. For example, looking for 10 in `[2, 3, 7, 8]`, the first pair you meet is `(1, 2)`. The pair-by-pair method from the lesson would find `(0, 3)` first, because it picks the smallest left position first. The site promises exactly one pair, so both orders hand back the same pair.

Look for 9 in `[2, 3, 3, 6]`. The table records "weight → index". When you reach the 6, the lookup finds the first piece that weighs 3.

| Index | Weight | Looking for | After the lookup |
| --- | --- | --- | --- |
| 0 | 2 | 7 | Record 2 → 0 |
| 1 | 3 | 6 | Record 3 → 1 |
| 2 | 3 | 6 | Keep 3 → 1 |
| 3 | 6 | 3 | Return `(1, 3)` |

`if let Some(left) = ...` runs the steps inside the braces only when the lookup finds a value, and `left` is a borrowed index. Use `i64` before subtracting, so the result fits even when the target and the weight have opposite signs.

```rust
use std::collections::HashMap;

fn find_pair(weights: &[i32], target: i32) -> Option<(usize, usize)> {
    let mut seen = HashMap::new();
    for (right, weight) in weights.iter().enumerate() {
        let weight = i64::from(*weight);
        let needed = i64::from(target) - weight;
        if let Some(left) = seen.get(&needed) {
            return Some((*left, right));
        }
        seen.entry(weight).or_insert(right);
    }
    None
}

fn main() {
    assert_eq!(find_pair(&[2, 3, 3, 6], 9), Some((1, 3)));
    println!("{:?}", find_pair(&[2, 3, 7, 8], 10));
}
```

To submit to the site, you can reuse lesson 21's `answer_positions` conversion.

Each piece of gear is visited at most once, and looking up and recording each entry takes a fixed amount of work on average, so the expected time for the whole sweep is `O(n)`. When every weight is different and no pair is found, the table grows to `n` entries, so the extra space is `O(n)`.

---

## The same table can count materials

Capybara keeps track of every material it picks up. Reuse lesson 18's `entry`, with the material name as the key and the quantity as the value. Each time Capybara picks up a handful of Springside Grass, borrow that entry from the table and add one. `get` on its own only borrows to look.

```rust
use std::collections::HashMap;

fn main() {
    let found = ["Springside Grass", "Warm Spring Stone", "Springside Grass", "Springside Grass"];
    let mut counts = HashMap::new();
    for material in found {
        let count = counts.entry(material).or_insert(0);
        *count += 1;
    }
    assert_eq!(counts.get("Springside Grass"), Some(&3));
    println!("{:?}", counts.get("Warm Spring Stone"));
}
```

Say there are `n` materials, `d` of them with different names, and each name has a limited length. Then the expected time to count them is `O(n)`, and the table holds `d` values, which takes `O(d)` extra space. Try swapping the names for the characters you get from walking through text in lesson 11. [LeetCode 242 · Valid Anagram](https://leetcode.com/problems/valid-anagram/) asks whether two pieces of text are made of the same characters in the same counts, in any order. [LeetCode 217 · Contains Duplicate](https://leetcode.com/problems/contains-duplicate/) only asks whether there's a repeat. Try lesson 18's `HashSet` and stop as soon as you hit a value you've already seen.

---

## Try it yourself

Finish the ferry's `find_pair`. Look up first, then record, and keep the earliest position of each weight. Return the earliest right position that can form a pair along with its earliest left partner, in `(left, right)` order. Use `i64` for the subtraction. Press **Ctrl+R** to check a single piece, equal weights, no answer, and several candidates.

```exercise
use std::collections::HashMap;

fn find_pair(weights: &[i32], target: i32) -> Option<(usize, usize)> {
    todo!()
}
```

```check
fn main() {
    assert_eq!(find_pair(&[], 8), None);
    assert_eq!(find_pair(&[4], 8), None);
    assert_eq!(find_pair(&[4, 4], 8), Some((0, 1)));
    assert_eq!(find_pair(&[5, 4, 2], 12), None);
    assert_eq!(find_pair(&[2, 3, 7, 8], 10), Some((1, 2)));
    assert_eq!(find_pair(&[2, 3, 3, 6], 9), Some((1, 3)));
    assert_eq!(find_pair(&[i32::MIN, 1, i32::MAX], i32::MAX - 1), None);
}
```

```solution
use std::collections::HashMap;

fn find_pair(weights: &[i32], target: i32) -> Option<(usize, usize)> {
    let mut seen = HashMap::new();
    for (right, weight) in weights.iter().enumerate() {
        let weight = i64::from(*weight);
        let needed = i64::from(target) - weight;
        if let Some(left) = seen.get(&needed) {
            return Some((*left, right));
        }
        seen.entry(weight).or_insert(right);
    }
    None
}
```
