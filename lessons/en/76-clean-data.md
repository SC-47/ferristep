## First decide which rows to keep

The same Orange Bridge can see two deaths within one second. Those two rows have the same coordinates and cause, but each still has its own event ID. A test session has one round number, and event IDs are only used within that round, so a record is identified by “round and event” together.

| Situation | What to do |
| --- | --- |
| A required time or x coordinate is missing | Skip it, and count it as one missing value |
| The same event shows up again in the same round | Keep the first complete record in input order |
| Two different events at the same position | Keep both |
| x is 0 | Keep it, because that's the map's left edge |

> ⚠️ Intuition trap
>
> A blank only means the coordinate wasn't recorded. Filling it with 0 would invent a death at the left side of the map.

---

## Keep the cleaning counts, then sort by time

First count how many rows came in, then count how many were removed for missing values and for duplicates. Each row ends up in exactly one outcome, so you can check that “input = kept + missing + duplicate”. If the first time an ID shows up it has a missing value, a later complete record can still be accepted.

```rust
fn main() {
    let mut events = [(30, 7), (10, 4), (20, 9), (20, 2)];
    events.sort_by_key(|&(time, id)| (time, id));
    assert_eq!(events, [(10, 4), (20, 2), (20, 9), (30, 7)]);
    println!("{events:?}");
}
```

In this data, time is the number of seconds since the round started. Sorting compares seconds first, then ID when the seconds match, so the output order is always the same. To compare real dates, first make them all `YYYY-MM-DD` with the month and day padded to two digits, and then text order matches date order. Continue with the last lesson's Cargo project: trim the whitespace around event names, then swap aliases of the same event for one consistent name. If one day has two different complete stock prices, list both for checking, and only keep the one you'll use after confirming the source. A date missing a closing price should also be left in the cleaning report, because you'll need it when drawing charts later.

---

## Try it yourself

This small CSV has only one round, and its columns are event ID, seconds, and x coordinate. The starter code turns blank numeric fields into `None`, and the format of every other field is already confirmed. Finish `clean` using the rules from the first two pages, and return the kept records, the number of missing values, and the number of duplicates. Order the output by seconds, then ID. Press **Ctrl+R** to check.

```exercise
use std::collections::HashSet;

fn rows(input: &str) -> impl Iterator<Item = (u32, Option<u32>, Option<i32>)> + '_ {
    input.lines().skip(1).map(|line| {
        let fields: Vec<_> = line.split(',').map(str::trim).collect();
        (fields[0].parse().unwrap(), fields[1].parse().ok(), fields[2].parse().ok())
    })
}

fn clean(input: &str) -> (Vec<(u32, u32, i32)>, usize, usize) {
    todo!()
}
```

```check
fn main() {
    let input = "id,time,x\n3,30, \n2,20,0\n1,10,0\n3,20,0\n2,5,9\n4,,1\n1,,2";
    let (kept, missing, duplicate) = clean(input);
    assert_eq!(kept, vec![(1, 10, 0), (2, 20, 0), (3, 20, 0)]);
    assert_eq!((missing, duplicate), (3, 1));
    assert_eq!(kept.len() + missing + duplicate, input.lines().count() - 1);
    assert_eq!(clean("id,time,x"), (vec![], 0, 0));
}
```

```solution
use std::collections::HashSet;

fn rows(input: &str) -> impl Iterator<Item = (u32, Option<u32>, Option<i32>)> + '_ {
    input.lines().skip(1).map(|line| {
        let fields: Vec<_> = line.split(',').map(str::trim).collect();
        (fields[0].parse().unwrap(), fields[1].parse().ok(), fields[2].parse().ok())
    })
}

fn clean(input: &str) -> (Vec<(u32, u32, i32)>, usize, usize) {
    let mut seen = HashSet::new();
    let mut kept = Vec::new();
    let mut missing = 0;
    let mut duplicate = 0;
    for (id, time, x) in rows(input) {
        let (Some(time), Some(x)) = (time, x) else {
            missing += 1;
            continue;
        };
        if seen.insert(id) {
            kept.push((id, time, x));
        } else {
            duplicate += 1;
        }
    }
    kept.sort_by_key(|&(id, time, _)| (time, id));
    (kept, missing, duplicate)
}
```
