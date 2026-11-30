## 一列紀錄有哪幾欄

第 74 課留下遊玩紀錄。這條路線從幾筆範例開始，你也可以直接使用這裡的資料。**CSV** 是用逗號分隔欄位的文字格式，第一列常用來寫欄名，稱為標題列。下面每一列記一次死亡。

| event_id | x | y | cause |
| --- | --- | --- | --- |
| 17 | 12 | 8 | 泡湯池,右岸 |
| 18 | ? | 5 | 橘子落石 |
| 19 | 0 | 5 | 橘子落石 |

第一筆的最後一欄在 CSV 中寫成 `"泡湯池,右岸"`。引號圈住整欄，裡面的逗號是文字的一部分。再往下讀時，第二筆的 `?` 無法轉成 x 座標。第三筆的 x 是有效的 0。

> ⚠️ 直覺陷阱
>
> 直接用逗號拆所有 CSV 會把引號內的逗號也拆開。檔案讀得開，也只代表取得了文字，轉換每列時仍可能出錯。

---

## 把文字讀成 Rust 的結構

`csv` 負責讀欄位和標題，`serde` 的 `Deserialize` 讓欄位可以依名稱轉成結構。欄位宣告成 `i32` 就要求文字能轉成整數。下面的 `deserialize()` 一次交出一個 `Result`。遇到能定位的壞列，把錯誤印出來，繼續看下一筆。這份範例的每筆紀錄都佔一行。一般 CSV 的引號內也可以換行，這時用套件提供的原始行號。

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
17,12,8,"泡湯池,右岸"
18,?,5,橘子落石
19,0,5,橘子落石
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
                    println!("第 {} 行：{error}", position.line());
                } else {
                    println!("{error}");
                }
            }
        }
    }

    let mut prices = csv::Reader::from_path("prices.csv")?;
    for row in prices.deserialize::<Price>() {
        let price = row?;
        println!("{} 開 {}、收 {}", price.date, price.open, price.close);
    }
    Ok(())
}
```

按 **Ctrl+R** 核對死亡編號 17、壞列行號 3、死亡編號 19 是否依序出現。股價是虛構資料，`open` 是當天第一筆價格，`close` 是當天最後一筆價格。這一段示範另一種策略：用 `?` 在第一筆讀取錯誤時結束。把三個檔案放進自己的 Cargo 專案重跑，再把一筆股價改成空白試試。

---

## 自己試試

`rows` 已將一份沒有引號、每列固定三欄的小 CSV 切開，並保留原來的行號。完成 `parse_prices`，交出成功的價格和所有壞列行號，各自保留原順序。日期去掉兩端空白後要有內容，本題的非空日期已經是正確格式。開盤和收盤都去掉兩端空白再轉成 `i32`，只要一欄轉換失敗，整列就記成壞列。按 **Ctrl+R** 檢查。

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
