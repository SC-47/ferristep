## 一欄一種資料，一列一場測試

Polars 的 `DataFrame` 是一張資料表。這張表的每一列是一場測試，欄位依序是版本（version）、關卡（stage）和通關秒數（seconds）。空值表示這場沒有可用的通關時間。

| 版本 | 關卡 | 通關秒數 |
| --- | --- | ---: |
| 0.2 | 泡湯池 | 20 |
| 0.2 | 泡湯池 | 空值 |
| 0.1 | 泡湯池 | 24 |
| 0.2 | 橘子林 | 31 |

**篩列**會從四場留下版本 0.2 的三場。**挑欄**可以只留下關卡和秒數。接著**分組**，把同關卡的列放到一起，再把每組換成一個數字，例如場次。結果剩兩列，一列是泡湯池 2 場，一列是橘子林 1 場。

> ⚠️ 直覺陷阱
>
> 泡湯池的 2 場包括通關秒數空白的那一場。問「幾場測試」要數列，問「幾筆有效秒數」要先去掉秒數空白的列。0 秒如果是有效讀數，就要算進有效筆數。

---

## 用 Polars 做一次

`df!` 從幾欄資料做成表。這份程式用英文短名 `bath` 和 `grove` 代表兩關。取出文字欄後，`equal` 為每列做一個真假值，`filter` 留下為真的列。`select` 挑欄，`group_by_stable` 依關卡分組並保留各組首次出現的順序。`count` 會數組內所有列，並以所選欄名加上 `_count` 命名結果。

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

第一次需要下載並編譯 Polars。這個專案只用到基本資料表功能，所以關閉了預設功能，並省略除錯資訊以減少編譯負擔。把同一份程式放到自己的 Cargo 專案，改用第 76 課留下的股價資料建立表。日期已經補齊位數時，可以用日期文字欄的 `gt_eq` 和 `lt_eq` 分別篩出區間起訖，依序套兩次 `filter`。試著核對剛好在兩個邊界的交易日都有留下。

---

## 自己試試

把同樣的計算寫成標準函式庫版本。`rows` 會交出關卡名與可有可無的秒數。為每個關卡回傳「總場次、有效秒數筆數、平均秒數」。用 `BTreeMap` 存結果，它和 `HashMap` 一樣能用鍵查值，並會依鍵的順序走訪。平均秒數是有值的秒數加總除以有值的筆數。整組沒有秒數時用 `None`。按 **Ctrl+R** 檢查。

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
