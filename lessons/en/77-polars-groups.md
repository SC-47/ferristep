## One kind of data per column, one test per row

A Polars `DataFrame` is a table of data. In this table, each row is one test run, and the columns are version, stage, and clear time in seconds. A null value means that run has no usable clear time.

| Version | Stage | Clear time (seconds) |
| --- | --- | ---: |
| 0.2 | Soak Pool | 20 |
| 0.2 | Soak Pool | null |
| 0.1 | Soak Pool | 24 |
| 0.2 | Orange Grove | 31 |

**Filtering rows** keeps three of the four runs, the ones on version 0.2. **Selecting columns** can keep just the stage and seconds. Next comes **grouping**, which puts rows from the same stage together and then turns each group into one number, such as the number of runs. That leaves two rows: Soak Pool with 2 runs, and Orange Grove with 1 run.

> ⚠️ Intuition trap
>
> Soak Pool's 2 runs include the one with a blank clear time. To ask “how many test runs”, count rows. To ask “how many valid times”, first drop the rows with blank seconds. If 0 seconds is a valid reading, it counts as a valid entry.

---

## Do it once with Polars

`df!` builds a table from a few columns of data. This program uses the short names `bath` and `grove` for the two stages. After taking out the text column, `equal` makes a true/false value for each row, and `filter` keeps the rows where it's true. `select` picks columns, and `group_by_stable` groups by stage while keeping each group in the order it first appeared. `count` counts every row in the group, and names the result with the chosen column name plus `_count`.

```cargo
// file: Cargo.toml
[package]
name = "playtest_groups"
version = "0.1.0"
edition = "2021"

[dependencies]
polars = { version = "=0.55.2", default-features = false }

[profile.dev]
debug = 0

// file: src/main.rs
use polars::prelude::*;

fn main() -> PolarsResult<()> {
    let trials = df!(
        "version" => ["0.2", "0.2", "0.1", "0.2"],
        "stage" => ["bath", "bath", "bath", "grove"],
        "seconds" => [Some(20i32), None, Some(24), Some(31)],
    )?;
    let current = trials.filter(&trials.column("version")?.str()?.equal("0.2"))?;
    let selected = current.select(["stage", "seconds"])?;
    let counts = selected.group_by_stable(["stage"])?.select(["seconds"]).count()?;
    let totals = counts.column("seconds_count")?.u32()?;
    assert_eq!(totals.get(0), Some(2));
    assert_eq!(totals.get(1), Some(1));
    println!("bath: {} rows, grove: {} row", totals.get(0).unwrap(), totals.get(1).unwrap());
    Ok(())
}
```

The first time, Polars has to be downloaded and compiled. This project only uses the basic table features, so it turns off the default features and leaves out debug info to make compiling lighter. Put the same program in your own Cargo project, and build a table from the stock price data lesson 76 left behind. When the dates are already zero-padded, you can use `gt_eq` and `lt_eq` on the date text column to filter the start and end of a range, applying `filter` twice in a row. Try checking that the trading days right on both edges are kept.

---

## Try it yourself

Write the same calculation using only the standard library. `rows` hands you a stage name and an optional number of seconds. For each stage, return “total runs, number of valid times, average time”. Store the result in a `BTreeMap`, which, like a `HashMap`, lets you look up values by key, and which walks through keys in order. The average is the sum of the seconds that exist divided by how many exist. When a group has no seconds at all, use `None`. Press **Ctrl+R** to check.

```exercise
use std::collections::BTreeMap;

fn rows(input: &str) -> impl Iterator<Item = (&str, Option<u32>)> {
    input.lines().skip(1).map(|line| {
        let (stage, seconds) = line.split_once(',').unwrap();
        (stage, seconds.parse().ok())
    })
}

fn groups(input: &str) -> BTreeMap<&str, (usize, usize, Option<f64>)> {
    todo!()
}
```

```check
fn main() {
    let input = "stage,seconds\nbath,0\ngrove,\nbath,5\nbath,\ngrove,";
    assert_eq!(groups(input), BTreeMap::from([
        ("bath", (3, 2, Some(2.5))),
        ("grove", (2, 0, None)),
    ]));
    assert!(groups("stage,seconds").is_empty());
}
```

```solution
use std::collections::BTreeMap;

fn rows(input: &str) -> impl Iterator<Item = (&str, Option<u32>)> {
    input.lines().skip(1).map(|line| {
        let (stage, seconds) = line.split_once(',').unwrap();
        (stage, seconds.parse().ok())
    })
}

fn groups(input: &str) -> BTreeMap<&str, (usize, usize, Option<f64>)> {
    let mut totals: BTreeMap<_, (usize, usize, f64)> = BTreeMap::new();
    for (stage, seconds) in rows(input) {
        let (runs, measured, sum) = totals.entry(stage).or_default();
        *runs += 1;
        if let Some(seconds) = seconds {
            *measured += 1;
            *sum += f64::from(seconds);
        }
    }

    let mut report = BTreeMap::new();
    for (stage, (runs, measured, sum)) in totals {
        let average = if measured == 0 { None } else { Some(sum / measured as f64) };
        report.insert(stage, (runs, measured, average));
    }
    report
}
```
