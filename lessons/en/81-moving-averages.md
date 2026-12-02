## Average the last few closing prices

The stock prices are made up. This is a coding exercise, so please don't treat it as investment advice. Simulating trades on past data is called **backtesting**, and a backtest can't predict future results.

Each day, take the closing prices of the last few trading days and compute one average. This window moves along with the trading days, the numbers you get are called a **moving average**, and drawing them as a line gives a **moving-average line**. On day 4, the two-day average is `(2 + 6) / 2 = 4`.

| Trading day | Close | 2-day average | 3-day average |
| --- | ---: | ---: | ---: |
| 1 | 4 | — | — |
| 2 | 2 | 3 | — |
| 3 | 2 | 2 | 2.67 |
| 4 | 6 | 4 | 3.33 |
| 5 | 6 | 6 | 4.67 |
| 6 | 2 | 4 | 4.67 |

The table is rounded to two decimal places, and later comparisons use the original values.

> ⚠️ Intuition trap
>
> With fewer than three trading days, the 3-day average is empty. Filling it with 0 would put a line that hasn't been calculated yet below the prices, and it could create a fake crossing.

---

## Compare yesterday and today side by side

The 2-day average uses fewer periods, so it's the **short average**, and the 3-day average is the **long average**. On day 3 the short average is below the long one, and on day 4 it moves above, which is called an **upward crossover**. From day 5 to day 6 it goes from above to below, which is called a **downward crossover**. A crossover is a **signal** marked by comparing two days, meaning the program notes that a condition became true.

When the market is closed, two neighboring trading days can be several calendar days apart. If a day was open but its closing price is missing, first try to look up the source. If it's still missing, leave the value blank when the window has a gap, and only calculate again once you have a run of consecutive closing prices.

This lesson also counts yesterday's equal values as the start of a crossover. Up needs yesterday's short average to be less than or equal to the long one, and today's short average to be greater than the long one. Down needs yesterday's short average to be greater than or equal to the long one, and today's short average to be less than the long one. If both lines are equal today, wait. If either line is missing a value, wait too.

First check the upward condition using days 3 and 4 from the table. Here we use the division results directly, and keep the decimals before comparing.

```rust
fn main() {
    let previous_short = 2.0;
    let previous_long = 8.0 / 3.0;
    let today_short = 4.0;
    let today_long = 10.0 / 3.0;
    if previous_short <= previous_long && today_short > today_long {
        println!("Upward crossover at the close of day 4");
    }
}
```

In your own Cargo project, read in the dates and closing prices from lesson 76, keep the trading days in order, and write each day's two averages and signal as new columns. Reuse lesson 79's drawing approach and give each line its own color. The legend reads close, 2-day, and 3-day, and draw dots on days 4 and 6 to check. When you hit an empty value, break the line.

---

## Try it yourself

The starter code uses `closes` to read the known closing prices from a small CSV, with dates from earliest to latest and every trading day present. Finish `moving_average` so it returns a sequence as long as the input. Where the window is too short, or the given length is 0, use `None` at that position. Then finish `crossover`, which compares each day's (short, long) pair for yesterday and today. Show the result with `Up`, `Down`, or `Wait`. Press **Ctrl+R** to check.

```exercise
#[derive(Debug, PartialEq, Eq)]
enum Signal { Up, Down, Wait }

fn closes(input: &str) -> Vec<i32> {
    input.lines().skip(1).map(|line| {
        let (_, close) = line.split_once(',').unwrap();
        close.parse().unwrap()
    }).collect()
}

fn moving_average(prices: &[i32], days: usize) -> Vec<Option<f64>> {
    todo!()
}

fn crossover(previous: (Option<f64>, Option<f64>), today: (Option<f64>, Option<f64>)) -> Signal {
    todo!()
}
```

```check
fn main() {
    use Signal::*;
    let prices = closes("date,close\n2025-01-02,4\n2025-01-03,2\n2025-01-06,2\n2025-01-07,6\n2025-01-08,6\n2025-01-09,2");
    let short = moving_average(&prices, 2);
    let long = moving_average(&prices, 3);
    assert_eq!(short, vec![None, Some(3.0), Some(2.0), Some(4.0), Some(6.0), Some(4.0)]);
    assert_eq!(long, vec![None, None, Some(8.0/3.0), Some(10.0/3.0), Some(14.0/3.0), Some(14.0/3.0)]);
    assert_eq!(moving_average(&[1, 2], 2), vec![None, Some(1.5)]);
    assert_eq!(moving_average(&[1, 2], 3), vec![None, None]);
    assert_eq!(moving_average(&[1, 2], 0), vec![None, None]);
    assert!(moving_average(&[], 2).is_empty());
    let signals: Vec<_> = (1..prices.len()).map(|i| {
        crossover((short[i - 1], long[i - 1]), (short[i], long[i]))
    }).collect();
    assert_eq!(signals, vec![Wait, Wait, Up, Wait, Down]);
    assert_eq!(crossover((Some(2.0), Some(2.0)), (Some(3.0), Some(2.0))), Up);
    assert_eq!(crossover((Some(2.0), Some(2.0)), (Some(1.0), Some(2.0))), Down);
    assert_eq!(crossover((Some(1.0), Some(2.0)), (Some(2.0), Some(2.0))), Wait);
    assert_eq!(crossover((Some(1.0), Some(2.0)), (None, Some(2.0))), Wait);
}
```

```solution
#[derive(Debug, PartialEq, Eq)]
enum Signal { Up, Down, Wait }

fn closes(input: &str) -> Vec<i32> {
    input.lines().skip(1).map(|line| {
        let (_, close) = line.split_once(',').unwrap();
        close.parse().unwrap()
    }).collect()
}

fn moving_average(prices: &[i32], days: usize) -> Vec<Option<f64>> {
    let mut averages = vec![None; prices.len()];
    if days == 0 || days > prices.len() {
        return averages;
    }
    for (index, window) in prices.windows(days).enumerate() {
        let total: f64 = window.iter().map(|&price| f64::from(price)).sum();
        averages[index + days - 1] = Some(total / days as f64);
    }
    averages
}

fn crossover(previous: (Option<f64>, Option<f64>), today: (Option<f64>, Option<f64>)) -> Signal {
    let ((Some(old_short), Some(old_long)), (Some(short), Some(long))) = (previous, today) else {
        return Signal::Wait;
    };
    if old_short <= old_long && short > long {
        Signal::Up
    } else if old_short >= old_long && short < long {
        Signal::Down
    } else {
        Signal::Wait
    }
}
```
