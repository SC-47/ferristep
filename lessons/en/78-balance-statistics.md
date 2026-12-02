## Before comparing weapons, write down the denominators

On the same version, the same stage, and the same skill setup, testers each play once with the Orange Dart and once with the Bamboo Staff. Each run only records “did you die at all”, so even if a run had three deaths, it counts as one run with a death. Dividing the runs with a death by all runs gives the **death rate** used here.

| Weapon | Total runs | Runs with a death | Death rate | Clear times (seconds) |
| --- | ---: | ---: | ---: | --- |
| Orange Dart | 5 | 2 | 40% | 20, 22, 24, 74 |
| Bamboo Staff | 2 | 1 | 50% | 23, 25 |

You can also die, revive, and still clear the stage, so the number of clears overlaps with the runs that had a death. Damage can be recorded separately as “how much HP each hit takes away”, along with the number of valid hits, so that time, deaths, and damage each have their own denominator.

> ⚠️ Intuition trap
>
> The Orange Dart has one more run with a death, but its death rate is lower. The Bamboo Staff has only two runs, and adding one more run with no death would drop it from 50% to about 33%. Show the run counts, the stage, and the setup first, then decide which tests to add.

---

## What the average, median, and standard deviation each tell you

The Orange Dart's average clear time is `(20 + 22 + 24 + 74) / 4 = 35` seconds. Sort the times and take the middle position to get the **median**. With an odd number of entries, take the one exactly in the middle. With an even number, average the middle two. Here that's `(22 + 24) / 2 = 23` seconds. The 74 seconds pulls the average up, and it's still worth going back to that run's play record.

**Standard deviation** describes how spread out the values are. First find how many seconds each entry is from the average, multiply each difference by itself, take the average of those, then take the square root. This lesson describes the set of records in hand, so we divide the sum of squared differences by the number of entries, which is called the population standard deviation. With 23 and 25 seconds as an example, the average is 24 seconds, the squared differences are 1 and 1, and the standard deviation is 1 second. With only one entry, the standard deviation is 0, and with no data at all there's no number to report.

```rust
fn main() {
    let seconds = [23.0_f64, 25.0];
    let average = seconds.iter().sum::<f64>() / seconds.len() as f64;
    let mut squared_differences = 0.0;
    for value in seconds {
        let difference = value - average;
        squared_differences += difference * difference;
    }
    let deviation = (squared_differences / seconds.len() as f64).sqrt();
    println!("Average {average} seconds, standard deviation {deviation} seconds");
}
```

Continue with lesson 77's Polars project. Add a weapon column, first limit the rows to the same version, stage, and skills, then group by weapon. Use `count()` for the total runs, and use `mean()` on a 0/1 column for whether the run had a death to get the death proportion. A null in the clear time column means no clear time was obtained, so use `mean()` and `median()` to aggregate the seconds that exist, and also put the number of valid entries in the comparison table. Compare with this lesson's small table to confirm each column's denominator.

---

## Try it yourself

`rows` gives you whether the player died, and an optional clear time in seconds. This CSV has already been filtered to the runs for one weapon. Finish `summarize` so it returns, in order, the total runs, the death rate, and the average, median, and population standard deviation of the valid seconds. The death rate is a decimal from 0 to 1. With no runs, the death rate is `None`, and with no clear times, all three time statistics are `None`. `sqrt()` finds a square root. Press **Ctrl+R** to check.

```exercise
fn rows(input: &str) -> impl Iterator<Item = (bool, Option<u32>)> + '_ {
    input.lines().skip(1).map(|line| {
        let (died, seconds) = line.split_once(',').unwrap();
        (died == "1", seconds.parse().ok())
    })
}

fn summarize(input: &str) -> (usize, Option<f64>, Option<f64>, Option<f64>, Option<f64>) {
    todo!()
}
```

```check
fn main() {
    assert_eq!(summarize("died,seconds"), (0, None, None, None, None));
    assert_eq!(summarize("died,seconds\n1,\n0,"), (2, Some(0.5), None, None, None));
    assert_eq!(summarize("died,seconds\n0,4"), (1, Some(0.0), Some(4.0), Some(4.0), Some(0.0)));
    assert_eq!(summarize("died,seconds\n1,5\n0,2\n0,5\n0,2"),
               (4, Some(0.25), Some(3.5), Some(3.5), Some(1.5)));
    let (runs, rate, average, median, deviation) = summarize("died,seconds\n0,14\n1,\n1,2\n0,2");
    assert_eq!((runs, rate, average, median), (4, Some(0.5), Some(6.0), Some(2.0)));
    assert!((deviation.unwrap() - 32.0_f64.sqrt()).abs() < 1e-9);
}
```

```solution
fn rows(input: &str) -> impl Iterator<Item = (bool, Option<u32>)> + '_ {
    input.lines().skip(1).map(|line| {
        let (died, seconds) = line.split_once(',').unwrap();
        (died == "1", seconds.parse().ok())
    })
}

fn summarize(input: &str) -> (usize, Option<f64>, Option<f64>, Option<f64>, Option<f64>) {
    let mut runs = 0;
    let mut deaths = 0;
    let mut times = Vec::new();
    for (died, seconds) in rows(input) {
        runs += 1;
        if died {
            deaths += 1;
        }
        if let Some(seconds) = seconds {
            times.push(seconds);
        }
    }
    if runs == 0 {
        return (0, None, None, None, None);
    }
    let rate = Some(deaths as f64 / runs as f64);
    if times.is_empty() {
        return (runs, rate, None, None, None);
    }

    times.sort_unstable();
    let count = times.len();
    let average = times.iter().map(|&time| f64::from(time)).sum::<f64>() / count as f64;
    let left = f64::from(times[(count - 1) / 2]);
    let right = f64::from(times[count / 2]);
    let median = (left + right) / 2.0;
    let squared_differences: f64 = times.iter().map(|&time| {
        let difference = f64::from(time) - average;
        difference * difference
    }).sum();
    let deviation = (squared_differences / count as f64).sqrt();
    (runs, rate, Some(average), Some(median), Some(deviation))
}
```
