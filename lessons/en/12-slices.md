## Find a hit by its position

Capybara has fought a few battles and recorded four hits. The usual attack of 5 against a defense of 2 still deals 3 damage. An **array** holds a fixed number of values of the same type. Write `[0, 3, 3, 1]` to make an array of four numbers.

An **index** is a position number starting at 0. Like the positions on the path in lesson 03, it uses the type `usize`. Use `history[index]` to get the value at that position.

```rust
fn main() {
    let history = [0, 3, 3, 1];
    let index: usize = 0;
    println!("Damage from the first hit: {}", history[index]);
}
```

> ⚠️ Intuition trap
>
> “The first hit” means hit number 1 in conversation, but its array index is 0. Try labeling all four values starting at 0. The last one has index 3.

---

## Borrow just the part you need

A **slice** borrows a continuous stretch of values from the original data. Last lesson's `&str` borrowed a stretch of text. Here, `&[i32]` lets a function borrow a stretch of integers. Use `&history[1..4]` for the last three hits. As in lesson 05, the range includes the start and stops just before the end.

```rust
fn total(hits: &[i32]) -> i32 {
    let mut sum = 0;
    for hit in hits {
        sum = sum + *hit;
    }
    sum
}

fn main() {
    let history = [0, 3, 3, 1];
    println!("Last three hits: {}", total(&history[1..4]));
    println!("All hits: {}", total(&history));
}
```

`for hit in hits` borrows one hit at a time. Use `*`, like in the repair from lesson 10, to read the number. To read them all, borrow the whole array. Rust passes `&history` as an `&[i32]`.

| Borrowed range | Indices included |
| --- | --- |
| `1..4` | 1、2、3 |
| `3..4` | 3 |
| `4..4` | None. The slice is empty. |

---

## Check positions before borrowing

The player can enter positions as `i32` numbers, including negatives. Check for a negative start and make sure the start doesn't come after the end. For a log of four hits, an end greater than 4 is **out of bounds**. Once you've checked the range, use `as usize` to **cast**, or convert, the positions to the type slicing needs. Here, the function returns 0 early for an invalid range.

```rust
fn total_range(history: &[i32], start: i32, end: i32) -> i32 {
    if start < 0 {
        return 0;
    }
    if end < start {
        return 0;
    }
    if end > history.len() as i32 {
        return 0;
    }

    let recent = &history[start as usize..end as usize];
    let mut sum = 0;
    for hit in recent {
        sum = sum + *hit;
    }
    sum
}

fn main() {
    let history = [0, 3, 3, 1];
    println!("{}", total_range(&history, 1, 4));
    println!("{}", total_range(&history, -1, 4));
}
```

`history.len()` gives the number of hits as a `usize`. Our logs are short enough to fit in an `i32`, so cast the length to `i32` for the comparison. A slice needs a start at or above 0, an end at or after the start, and an end no greater than the length.

> ⚠️ Intuition trap
>
> You might expect casting `-1` with `as usize` to stop at 0. It actually becomes a very large number. To reject a negative position, check the original `i32` before casting.

---

## Try it yourself

Add the steps to check the positions and add up the hits. Keep the same assumption about short logs and return 0 for an invalid range. For a valid range, borrow the hits from `start` up to but excluding `end` and call the supplied `total` function. Press **Ctrl+R** to check a normal range, an empty range, the last position, and invalid ranges.

```exercise
fn total(hits: &[i32]) -> i32 {
    let mut sum = 0;
    for hit in hits {
        sum = sum + *hit;
    }
    sum
}

fn total_range(history: &[i32], start: i32, end: i32) -> i32 {
    todo!()
}
```

```check
fn main() {
    let history = [0, 3, 3, 1];
    assert_eq!(total_range(&history, 1, 4), 7);
    assert_eq!(total_range(&history, 4, 4), 0);
    assert_eq!(total_range(&history, 3, 4), 1);
    assert_eq!(total_range(&history, -1, 3), 0);
    assert_eq!(total_range(&history, 0, -1), 0);
    assert_eq!(total_range(&history, 3, 2), 0);
    assert_eq!(total_range(&history, 2, 5), 0);
    assert_eq!(total_range(&[3], 0, 1), 3);
}
```

```solution
fn total(hits: &[i32]) -> i32 {
    let mut sum = 0;
    for hit in hits {
        sum = sum + *hit;
    }
    sum
}

fn total_range(history: &[i32], start: i32, end: i32) -> i32 {
    if start < 0 {
        return 0;
    }
    if end < start {
        return 0;
    }
    if end > history.len() as i32 {
        return 0;
    }

    total(&history[start as usize..end as usize])
}
```
