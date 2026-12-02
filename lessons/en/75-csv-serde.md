## Which columns make up one record

Lesson 74 left behind playtest records. This route starts with a few sample rows, and you can use the data right here. **CSV** is a text format that separates fields with commas, and the first line often holds the column names, called the header row. Each row below records one death.

| event_id | x | y | cause |
| --- | --- | --- | --- |
| 17 | 12 | 8 | Soak Pool, right bank |
| 18 | ? | 5 | Orange rockfall |
| 19 | 0 | 5 | Orange rockfall |

In CSV, the first row's last field is written as `"Soak Pool, right bank"`. The quotes wrap the whole field, so the comma inside is part of the text. Reading on, the second row's `?` can't be turned into an x coordinate. The third row's x is a valid 0.

> ⚠️ Intuition trap
>
> If you split every CSV line on commas, you'll also split the commas inside quotes. Being able to open a file only means you got the text. Converting each row can still fail.

---

## Read the text into a Rust struct

`csv` reads the fields and the header, and serde's `Deserialize` lets fields be converted into a struct by name. Declaring a field as `i32` requires that its text can be converted to an integer. The `deserialize()` below hands you one `Result` at a time. When a bad row can be located, print the error and go on to the next one. In this example every record fits on one line. In general CSV, quoted fields can contain line breaks, so in that case use the line number the crate provides.

```cargo
// file: Cargo.toml
[package]
name = "read_trials"
version = "0.1.0"
edition = "2021"

[dependencies]
csv = "=1.4.0"
serde = { version = "=1.0.229", features = ["derive"] }

// file: deaths.csv
event_id,x,y,cause
17,12,8,"Soak Pool, right bank"
18,?,5,Orange rockfall
19,0,5,Orange rockfall
// file: prices.csv
date,open,close
2025-01-02,10,11
2025-01-03,11,12
// file: src/main.rs
use serde::Deserialize;

#[derive(Deserialize)]
struct Death {
    event_id: u32,
    x: i32,
    y: i32,
    cause: String,
}

#[derive(Deserialize)]
struct Price {
    date: String,
    open: i32,
    close: i32,
}

fn main() -> Result<(), csv::Error> {
    let mut deaths = csv::Reader::from_path("deaths.csv")?;
    for row in deaths.deserialize::<Death>() {
        match row {
            Ok(death) => println!("#{} ({}, {}) {}", death.event_id, death.x, death.y, death.cause),
            Err(error) => {
                if let Some(position) = error.position() {
                    println!("Line {}: {error}", position.line());
                } else {
                    println!("{error}");
                }
            }
        }
    }

    let mut prices = csv::Reader::from_path("prices.csv")?;
    for row in prices.deserialize::<Price>() {
        let price = row?;
        println!("{} open {}, close {}", price.date, price.open, price.close);
    }
    Ok(())
}
```

Press **Ctrl+R** and check that death 17, the bad row on line 3, and death 19 show up in that order. The stock prices are made up, where `open` is the day's first price and `close` is the day's last price. This part shows a different strategy: use `?` to stop at the first read error. Put the three files in your own Cargo project and run it again, then try changing one price to blank.

---

## Try it yourself

`rows` has already split a small CSV with no quotes and exactly three columns per row, and it keeps the original line numbers. Finish `parse_prices` so it returns the prices that parsed and the line numbers of all bad rows, each keeping its original order. After trimming whitespace from both ends, the date must not be empty, and in this exercise a non-empty date is already in the right format. Trim the open and close values and convert them to `i32`. If either column fails to convert, the whole row counts as bad. Press **Ctrl+R** to check.

```exercise
#[derive(Debug, PartialEq, Eq)]
struct Price<'a> {
    date: &'a str,
    open: i32,
    close: i32,
}

fn rows(input: &str) -> impl Iterator<Item = (usize, &str, &str, &str)> {
    input.lines().enumerate().skip(1).map(|(i, line)| {
        let fields: Vec<_> = line.split(',').collect();
        (i + 1, fields[0], fields[1], fields[2])
    })
}

fn parse_prices(input: &str) -> (Vec<Price<'_>>, Vec<usize>) {
    todo!()
}
```

```check
fn main() {
    let input = "date,open,close\n2025-01-02,,11\n 2025-01-03 , 11 ,12\n ,12,13\n2025-01-07,12,no\n2025-01-08,13,14";
    assert_eq!(parse_prices(input), (
        vec![Price { date: "2025-01-03", open: 11, close: 12 },
             Price { date: "2025-01-08", open: 13, close: 14 }],
        vec![2, 4, 5],
    ));
    assert_eq!(parse_prices("date,open,close"), (vec![], vec![]));
}
```

```solution
#[derive(Debug, PartialEq, Eq)]
struct Price<'a> {
    date: &'a str,
    open: i32,
    close: i32,
}

fn rows(input: &str) -> impl Iterator<Item = (usize, &str, &str, &str)> {
    input.lines().enumerate().skip(1).map(|(i, line)| {
        let fields: Vec<_> = line.split(',').collect();
        (i + 1, fields[0], fields[1], fields[2])
    })
}

fn parse_prices(input: &str) -> (Vec<Price<'_>>, Vec<usize>) {
    let mut prices = Vec::new();
    let mut bad_lines = Vec::new();
    for (line, date, open, close) in rows(input) {
        let date = date.trim();
        match (open.trim().parse(), close.trim().parse()) {
            (Ok(open), Ok(close)) if !date.is_empty() => prices.push(Price { date, open, close }),
            _ => bad_lines.push(line),
        }
    }
    (prices, bad_lines)
}
```
