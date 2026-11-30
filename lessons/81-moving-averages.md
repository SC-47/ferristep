## 用最近幾個收盤價算平均

股價是虛構的。這是程式練習，請勿當成投資建議。用過去資料模擬交易叫**回測**，回測無法預測未來結果。

每天取最近幾個交易日的收盤價，算一次平均。這段視窗跟著交易日移動，所得的數字叫**移動平均**，畫成線就叫**均線**。第 4 天的兩日平均是 `(2 + 6) / 2 = 4`。

| 交易日 | 收盤 | 兩日均線 | 三日均線 |
| --- | ---: | ---: | ---: |
| 1 | 4 | — | — |
| 2 | 2 | 3 | — |
| 3 | 2 | 2 | 2.67 |
| 4 | 6 | 4 | 3.33 |
| 5 | 6 | 6 | 4.67 |
| 6 | 2 | 4 | 4.67 |

表格四捨五入到小數兩位，後面的比較會用原始數值。

> ⚠️ 直覺陷阱
>
> 不足三個交易日的三日均線是空值。填成 0 會把尚未算出的線放到價格下方，可能製造出假的交叉。

---

## 同時看昨天和今天的相對位置

兩日均線使用的期數較短，叫**短線**，三日均線叫**長線**。第 3 天短線在長線下方，第 4 天換到上方，這叫**向上交叉**。第 5 到第 6 天從上方換到下方，這叫**向下交叉**。交叉是依兩日比較標出的**訊號**，也就是程式記下的一次條件成立。

市場休息時，前後兩個交易日可以隔好幾個日曆日。若某交易日有開市卻缺收盤資料，先試著補查來源。仍缺值時，視窗內有缺值就保留空白，等到重新湊齊連續的收盤資料才算。

本課把昨天相等也算在交叉的起點。向上需要昨天短線小於或等於長線，且今天短線大於長線。向下需要昨天短線大於或等於長線，且今天短線小於長線。今天兩線相等就先等，有任何一條線缺值也先等。

先用表格中第 3、4 天的價格驗算向上條件。這裡直接用除法結果，比較前先保留小數。

```rust
fn main() {
    let previous_short = 2.0;
    let previous_long = 8.0 / 3.0;
    let today_short = 4.0;
    let today_long = 10.0 / 3.0;
    if previous_short <= previous_long && today_short > today_long {
        println!("第 4 天收盤出現向上交叉");
    }
}
```

在自己的 Cargo 專案讀入第 76 課的日期與收盤價，保留交易日順序，把每天的兩條均線與訊號寫成新欄。沿用第 79 課的畫法為每條線換個顏色，圖例寫收盤、兩日、三日，並在第 4 與第 6 天畫點核對。遇到空值就把線斷開。

---

## 自己試試

起始程式用 `closes` 讀取小 CSV 的已知收盤價，日期從早到晚且每個交易日都有資料。完成 `moving_average`，交出與輸入等長的序列。視窗長度不足或指定長度為 0 時，該位置用 `None`。再完成 `crossover`，比較前後兩天各自的（短線、長線）。用 `Up`、`Down` 或 `Wait` 表示結果。按 **Ctrl+R** 檢查。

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
