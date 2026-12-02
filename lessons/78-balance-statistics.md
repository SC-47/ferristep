## 比武器前，先把分母寫下來

同一版本、同一關卡、同一技能配置下，測試者分別拿武器橘之鏢和溫泉竹杖走一次。每場只記「有沒有死過」，所以即使同一場死了三次，也只算一場有死亡。用有死亡的場次除以所有場次，得到這裡的**死亡率**。

| 武器 | 總場次 | 有死亡的場次 | 死亡率 | 已通關耗時（秒） |
| --- | ---: | ---: | ---: | --- |
| 橘之鏢 | 5 | 2 | 40% | 20、22、24、74 |
| 溫泉竹杖 | 2 | 1 | 50% | 23、25 |

死亡後也可以重生並通關，所以通關數量與有死亡的場次會重疊。傷害可另記成「每次命中扣多少血」，並列出有效命中數，讓耗時、死亡與傷害各有自己的分母。

> ⚠️ 直覺陷阱
>
> 橘之鏢多出一場有死亡的紀錄，但它的死亡率較低。溫泉竹杖只有兩場，再加入一次無死亡的測試就會從 50% 變成約 33%。先呈現場次、關卡和配置，再決定要補哪些測試。

---

## 平均、中位數與標準差各回答什麼

橘之鏢耗時的平均是 `(20 + 22 + 24 + 74) / 4 = 35` 秒。排序後取中間位置得到**中位數**。筆數是奇數時取正中間那筆，偶數時對中間兩筆取平均。這裡是 `(22 + 24) / 2 = 23` 秒。74 秒把平均拉高，仍值得回看那一場的遊玩紀錄。

**標準差**用來描述數值散得多開。先算每筆與平均差幾秒，將差乘自己、取平均，再開平方。本課描述手上這組紀錄，平方差的和除以筆數，稱為母體標準差。以 23、25 秒為例，平均 24 秒，平方差是 1 和 1，標準差就是 1 秒。資料只有一筆時標準差為 0，沒有任何資料時就沒有可報告的數字。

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
    println!("平均 {average} 秒，標準差 {deviation} 秒");
}
```

沿用第 77 課的 Polars 專案。新增武器欄，先限定同版本、同關卡和同技能，再依武器分組。用 `count()` 得總場次，用有無死亡的 0／1 欄做 `mean()` 得死亡比例。通關時間欄的空值代表未取得通關時間，用 `mean()` 和 `median()` 聚合有值的秒數，再把有效筆數也列在比較表。對照本課小表確認每欄的分母。

---

## 自己試試

`rows` 提供是否死過，以及可有可無的通關秒數。這份 CSV 已經篩到某一種武器的測試場次。完成 `summarize`，依序回傳總場次、死亡率、有效秒數的平均、中位數和母體標準差。死亡率用 0 到 1 的小數。沒場次時死亡率是 `None`，沒通關秒數時三種耗時統計都用 `None`。`sqrt()` 可以求平方根。按 **Ctrl+R** 檢查。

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
