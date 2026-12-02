## Draw death positions as a grid

The Soak Pool stage is 40 wide and 30 tall. The top-left corner is (0, 0), and y points down. Cut it into cells every 10 coordinate units: x from 0 to 9 goes in column 0, and 10 to 19 goes in column 1. Find the row from y in the same way. Check the range first, then use integer division by 10.

The numbers in this text heatmap are death counts. A **legend** explains how to read the chart, and here “·” means 0 deaths, with bigger numbers meaning more deaths.

| y \ x | 0–9 | 10–19 | 20–29 | 30–39 |
| --- | --- | --- | --- | --- |
| 0–9 | · | · | · | · |
| 10–19 | 1 | 4 | 2 | · |
| 20–29 | · | 1 | · | · |

After you spot the 4 deaths in row 1, count how many passes went through. If those 4 deaths came from 20 passes, the danger ratio is 20%. If the 2 deaths next to it came from only 4 passes, that's 50%. Here each pass records at most one death. A cell nobody passed through has no ratio to calculate.

> ⚠️ Intuition trap
>
> The darkest cell on the chart means the most deaths. To find where each pass is most likely to go wrong, you also need to look at the number of passes.

---

## Output two charts with plotters

The line chart's horizontal axis is the order of trading days, and the vertical axis is price. Below are four made-up trading days, and day 2 had trading but no closing data. Keep that day's position, and only connect neighboring points that both have values. These made-up prices are only for practicing code.

`plotters` draws the chart to an output location you choose. The example uses `SVGBackend` to output an SVG file you can open in a browser. `build_cartesian_2d` defines the range of each of the two axes, `configure_mesh` sets up the axes and grid lines, and `draw_series` puts points, lines, or squares on the chart. At the end, `present` finishes writing the file.

The heatmap's squares are given by coordinates. Because a chart's y axis normally increases upward, the y range is written as `30..0` here, so the top of the chart is still the stage's y = 0. The legend on the right draws the colors used for 0 through 4 deaths.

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

Put the two project files in your own Cargo project, run `cargo run` to produce the image files, and then open them from the project folder. Confirm that day 2 of the prices is left blank and that the cell with the most deaths falls in the range x 10–19 and y 10–19. When you draw causes of death or stage versions separately, keep the same coordinates and legend, so you can tell whether the counts really changed.

---

## Try it yourself

`positions` reads the cleaned death coordinates from a small CSV. Finish `heatmap` so it skips points outside the stage and fills three rows and four columns using the rules on the first page, with the index order `grid[row][column]`. x = 40 or y = 30 is already outside the stage. `risk` returns the death ratio for one cell, and returns `None` when nobody passed through. Press **Ctrl+R** to check.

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
