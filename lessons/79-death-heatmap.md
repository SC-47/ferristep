## 把死亡位置畫成一張格子圖

泡湯池關卡寬 40、高 30，左上角是 (0, 0)，y 向下。每 10 個座標單位切一格，x 在 0 到 9 放第 0 欄，10 到 19 放第 1 欄。y 也用同樣的方式找第幾列。先檢查範圍，再用整數除以 10。

這張文字熱點圖的數字是死亡次數。**圖例**說明怎麼讀圖，這裡用「·」表示 0 次，數字越大代表死亡越多。

| y ＼ x | 0–9 | 10–19 | 20–29 | 30–39 |
| --- | --- | --- | --- | --- |
| 0–9 | · | · | · | · |
| 10–19 | 1 | 4 | 2 | · |
| 20–29 | · | 1 | · | · |

看見第 1 列的 4 次死亡後，再數有幾趟經過。若 4 次死亡來自 20 趟經過，危險比例是 20%。旁邊的 2 次若只經過 4 趟，就是 50%。這裡每趟經過最多記一次死亡。沒經過的格子沒有可算的比例。

> ⚠️ 直覺陷阱
>
> 圖上最深的格子代表死亡多。要找每次經過最容易出事的地方，還得看經過次數。

---

## 用 plotters 輸出兩張圖

折線圖的橫軸是交易日順序，縱軸是價格。下面有四個虛構交易日，第 2 天有交易卻少了收盤資料。保留那天的位置，只連接相鄰且都有數值的點。這些虛構價格只用於練習寫程式。

`plotters` 將圖畫到指定的輸出位置。範例用 `SVGBackend` 輸出可用瀏覽器開啟的 SVG 圖檔。`build_cartesian_2d` 定義兩個軸各自的範圍，`configure_mesh` 設定座標軸與格線，`draw_series` 把點、線或方格放上去。最後用 `present` 完成寫檔。

熱點圖的方格以座標表示。因為圖表的 y 軸預設往上增加，這裡把 y 的範圍寫成 `30..0`，使圖上的頂端仍然是關卡的 y = 0。右側圖例一起畫出 0 到 4 次分別用的顏色。

```cargo
// file: Cargo.toml
[package]
name = "draw_trials"
version = "0.1.0"
edition = "2021"

[dependencies]
plotters = { version = "=0.3.7", default-features = false, features = ["svg_backend"] }

// file: src/main.rs
use plotters::prelude::*;
use std::error::Error;

fn prices() -> Result<(), Box<dyn Error>> {
    let closing = [(1, Some(10)), (2, None), (3, Some(12)), (4, Some(11))];
    let root = SVGBackend::new("prices.svg", (520, 300)).into_drawing_area();
    root.fill(&WHITE)?;
    let mut chart = ChartBuilder::on(&root)
        .caption("Sample closing prices", ("sans-serif", 22))
        .margin(16)
        .x_label_area_size(40)
        .y_label_area_size(48)
        .build_cartesian_2d(1..5, 8..14)?;
    chart.configure_mesh().x_desc("Trading day").y_desc("Price (units)").draw()?;
    for pair in closing.windows(2) {
        if let (Some(a), Some(b)) = (pair[0].1, pair[1].1) {
            chart.draw_series([PathElement::new(vec![(pair[0].0, a), (pair[1].0, b)], BLUE)])?;
        }
    }
    chart.draw_series(closing.into_iter().filter_map(|(day, price)| {
        price.map(|price| Circle::new((day, price), 4, BLUE.filled()))
    }))?;
    root.present()?;
    Ok(())
}

fn shade(count: usize) -> RGBColor {
    let green = 245 - 48 * count as u8;
    RGBColor(255, green, green - 5)
}

fn heatmap() -> Result<(), Box<dyn Error>> {
    let counts = [[0, 0, 0, 0], [1, 4, 2, 0], [0, 1, 0, 0]];
    let root = SVGBackend::new("deaths.svg", (560, 350)).into_drawing_area();
    root.fill(&WHITE)?;
    let (plot, legend) = root.split_horizontally(425);
    let mut chart = ChartBuilder::on(&plot)
        .caption("Bathhouse deaths", ("sans-serif", 22))
        .margin(16)
        .x_label_area_size(40)
        .y_label_area_size(48)
        .build_cartesian_2d(0..40, 30..0)?;
    chart.configure_mesh().disable_mesh().x_desc("x").y_desc("y").draw()?;

    for (row, values) in counts.iter().enumerate() {
        for (column, &count) in values.iter().enumerate() {
            let x = column as i32 * 10;
            let y = row as i32 * 10;
            chart.draw_series([Rectangle::new([(x, y), (x + 10, y + 10)], shade(count).filled())])?;
            chart.draw_series([Rectangle::new([(x, y), (x + 10, y + 10)], BLACK.stroke_width(1))])?;
        }
    }

    legend.draw(&Text::new("Deaths per cell", (6, 43), ("sans-serif", 16)))?;
    for count in 0..=4 {
        let y = 58 + count as i32 * 26;
        legend.draw(&Rectangle::new([(6, y), (24, y + 18)], shade(count).filled()))?;
        legend.draw(&Text::new(count.to_string(), (33, y + 14), ("sans-serif", 16)))?;
    }
    root.present()?;
    Ok(())
}

fn main() -> Result<(), Box<dyn Error>> {
    prices()?;
    heatmap()?;
    println!("Wrote prices.svg and deaths.svg");
    Ok(())
}
```

把兩個專案檔放到自己的 Cargo 專案，用 `cargo run` 產出圖檔，再從專案目錄開啟它們。確認價格第 2 天有留白、死亡最多的格子落在 x 為 10–19、y 為 10–19 的範圍。把死因或關卡版本分開畫時，固定同一套座標和圖例，才看得出數量有沒有變。

---

## 自己試試

`positions` 會讀取小 CSV 裡已清理的死亡座標。完成 `heatmap`，跳過關卡外的點，依照第 1 頁的規則填入三列四欄，索引順序是 `grid[列][欄]`。x = 40 或 y = 30 已在關卡外。`risk` 回傳單格的死亡比例，沒有任何經過時回傳 `None`。按 **Ctrl+R** 檢查。

```exercise
fn positions(input: &str) -> impl Iterator<Item = (i32, i32)> + '_ {
    input.lines().skip(1).map(|line| {
        let (x, y) = line.split_once(',').unwrap();
        (x.parse().unwrap(), y.parse().unwrap())
    })
}

fn heatmap(input: &str) -> [[usize; 4]; 3] {
    todo!()
}

fn risk(deaths: usize, visits: usize) -> Option<f64> {
    todo!()
}
```

```check
fn main() {
    let input = "x,y\n0,0\n9,9\n10,0\n0,10\n10,10\n39,29\n-1,0\n0,-1\n40,20\n20,30";
    assert_eq!(heatmap(input), [[2, 1, 0, 0], [1, 1, 0, 0], [0, 0, 0, 1]]);
    assert_eq!(heatmap("x,y"), [[0; 4]; 3]);
    assert_eq!(risk(0, 0), None);
    assert_eq!(risk(0, 4), Some(0.0));
    assert_eq!(risk(2, 4), Some(0.5));
}
```

```solution
fn positions(input: &str) -> impl Iterator<Item = (i32, i32)> + '_ {
    input.lines().skip(1).map(|line| {
        let (x, y) = line.split_once(',').unwrap();
        (x.parse().unwrap(), y.parse().unwrap())
    })
}

fn heatmap(input: &str) -> [[usize; 4]; 3] {
    let mut grid = [[0; 4]; 3];
    for (x, y) in positions(input) {
        if (0..40).contains(&x) && (0..30).contains(&y) {
            let column = (x / 10) as usize;
            let row = (y / 10) as usize;
            grid[row][column] += 1;
        }
    }
    grid
}

fn risk(deaths: usize, visits: usize) -> Option<f64> {
    if visits == 0 {
        None
    } else {
        Some(deaths as f64 / visits as f64)
    }
}
```
