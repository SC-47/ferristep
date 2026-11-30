## 今天收盤辨認，明天開盤才成交

**回測**把一套規則放回一段歷史紀錄，依時間順序模擬當時會發生的交易。這裡使用虛構股價。這是程式練習，請勿當成投資建議。回測無法預測未來結果。

本課從現金 20 開始，同時最多持有一股，也不能借錢或賣出沒持有的股票。向上訊號嘗試買一股，向下訊號嘗試賣手上的一股。每次成功交易收固定費用 1，所有金額都用整數單位。每個訊號只嘗試一次。這個模擬假設成交價恰好等於下一個交易日的開盤價。

| 交易日 | 開盤 | 收盤 | 收盤才知道的訊號 | 開盤動作 |
| --- | ---: | ---: | --- | --- |
| 4 | 5 | 6 | 向上 | 無 |
| 5 | 6 | 6 | 等待 | 買一股 |
| 6 | 5 | 2 | 向下 | 無 |
| 7 | 3 | 3 | 等待 | 賣一股 |

> ⚠️ 直覺陷阱
>
> 先用第 4 天的收盤價判定向上，再用第 4 天的開盤價買，等於把之後才知道的事拿到早上用。若訊號出現在最後一天，這段資料裡也沒有下一個開盤可以成交。

---

## 每天把帳對上

每天記下剩餘現金、持股數量、累計費用與**權益**。權益是現金加上「股數 × 當天收盤價」。這個計法會為期末仍持有的一股估值。除非實際模擬了賣出，期末就沒有多收一筆賣出費。

| 交易日 | 現金變動 | 現金 | 股數 | 累計費用 | 收盤權益 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 4 | 0 | 20 | 0 | 0 | 20 |
| 5 | −6 −1 | 13 | 1 | 1 | 19 |
| 6 | 0 | 13 | 1 | 1 | 15 |
| 7 | +3 −1 | 15 | 0 | 2 | 15 |

從交易逐筆加回去，期末權益應等於「起始現金 − 買入價總和 + 賣出價總和 − 費用總和 + 期末持股價值」。上表是 `20 − 6 + 3 − 2 + 0 = 15`。若只模擬到第 6 天，就會有 `20 − 6 + 0 − 1 + 2 = 15`，此時還有一股。兩種結果金額相同，帳上的現金與持股不同。

按 **Ctrl+R** 核對第 6 天仍持有一股的帳。兩種算式拆帳的方式不同，算出的數字應該相同。

```rust
fn main() {
    let cash = 13;
    let shares = 1;
    let close = 2;
    let equity = cash + shares * close;

    let from_trades = 20 - 6 - 1 + close;
    assert_eq!(equity, from_trades);
    println!("第 6 天收盤權益 {equity}");
}
```

要有對照，可以用同一段資料模擬**買入後持有**。從第 1 天開盤（假設是 4）買一股，付同樣的費用 1，此後持有到第 7 天估值。期末權益是 `20 − 4 − 1 + 3 = 18`。兩組的起始金額、持股上限和期末估值日相同。

---

## 自己試試

`days` 讀取已按日期排序、金額很小的虛構 CSV。第三欄的 `up`／`down` 是**當天收盤**後得到的訊號，`wait` 表示沒有交易請求。完成 `backtest`，交出每天收盤的帳。按前頁更新現金、股數、累計費用與權益。買入時須付得出開盤價加費用。若賣出所得扣費後會讓現金變負，跳過該筆。按 **Ctrl+R** 檢查。檢查會另用成交金額核算期末權益。

```exercise
#[derive(Clone, Copy)]
enum Signal { Up, Down, Wait }

#[derive(Debug, PartialEq, Eq)]
struct Account {
    cash: i64,
    shares: i64,
    fees: i64,
    equity: i64,
}

fn days(input: &str) -> impl Iterator<Item = (i64, i64, Signal)> + '_ {
    input.lines().skip(1).map(|line| {
        let fields: Vec<_> = line.split(',').collect();
        let signal = match fields[2] {
            "up" => Signal::Up,
            "down" => Signal::Down,
            _ => Signal::Wait,
        };
        (fields[0].parse().unwrap(), fields[1].parse().unwrap(), signal)
    })
}

fn backtest(input: &str, starting_cash: i64, fee: i64) -> Vec<Account> {
    todo!()
}
```

```check
fn main() {
    let start = 20;
    let fee = 1;
    let input = "open,close,signal\n5,6,up\n6,6,wait\n5,2,down\n3,3,wait";
    let ledger = backtest(input, start, fee);
    assert_eq!(ledger, vec![
        Account { cash: 20, shares: 0, fees: 0, equity: 20 },
        Account { cash: 13, shares: 1, fees: 1, equity: 19 },
        Account { cash: 13, shares: 1, fees: 1, equity: 15 },
        Account { cash: 15, shares: 0, fees: 2, equity: 15 },
    ]);

    let bought_at = 6;
    let sold_at = 3;
    assert_eq!(ledger[3].equity, start - bought_at + sold_at - 2 * fee);
    let until_day_six = input.rsplit_once('\n').unwrap().0;
    let holding = backtest(until_day_six, start, fee);
    assert_eq!(holding, ledger[..3]);
    assert_eq!(holding[2].equity, start - bought_at - fee + 2);

    let unaffordable = backtest(input, 6, fee);
    assert!(unaffordable.iter().all(|day| day.equity == 6 && day.fees == 0 && day.shares == 0));
    let repeats = backtest("open,close,signal\n1,1,up\n3,3,up\n4,4,wait", 20, 1);
    assert_eq!(repeats[2], Account { cash: 16, shares: 1, fees: 1, equity: 20 });
    let cannot_pay_sell_fee = backtest("open,close,signal\n1,1,up\n1,1,down\n0,0,wait", 3, 2);
    assert_eq!(cannot_pay_sell_fee[2], Account { cash: 0, shares: 1, fees: 2, equity: 0 });
    assert!(backtest("open,close,signal", start, fee).is_empty());
}
```

```solution
#[derive(Clone, Copy)]
enum Signal { Up, Down, Wait }

#[derive(Debug, PartialEq, Eq)]
struct Account {
    cash: i64,
    shares: i64,
    fees: i64,
    equity: i64,
}

fn days(input: &str) -> impl Iterator<Item = (i64, i64, Signal)> + '_ {
    input.lines().skip(1).map(|line| {
        let fields: Vec<_> = line.split(',').collect();
        let signal = match fields[2] {
            "up" => Signal::Up,
            "down" => Signal::Down,
            _ => Signal::Wait,
        };
        (fields[0].parse().unwrap(), fields[1].parse().unwrap(), signal)
    })
}

fn backtest(input: &str, starting_cash: i64, fee: i64) -> Vec<Account> {
    let mut cash = starting_cash;
    let mut shares = 0;
    let mut fees = 0;
    let mut previous = Signal::Wait;
    let mut ledger = Vec::new();
    for (open, close, signal) in days(input) {
        match previous {
            Signal::Up if shares == 0 && cash >= open + fee => {
                cash -= open + fee;
                shares = 1;
                fees += fee;
            }
            Signal::Down if shares == 1 && cash + open >= fee => {
                cash += open - fee;
                shares = 0;
                fees += fee;
            }
            _ => {}
        }
        ledger.push(Account { cash, shares, fees, equity: cash + shares * close });
        previous = signal;
    }
    ledger
}
```

---

## 專案｜交出一份能重跑的分析

1. 把遊戲紀錄與股價樣本留在自己的 Cargo 專案，說明每列在記什麼。從原始 CSV 跑到清理報告，驗證筆數對得上。
2. 用遊戲資料產出死亡熱點圖和武器比較表。留下一個可以手算的格子，以及有死亡的場次和總場次。在 Jupyter 從空狀態全跑一次，讓下一個人能沿同一順序核對。
3. 用虛構股價產出收盤價、均線和交叉訊號，再產出交易表。交易表加上訊號日期、成交日期、開盤價和費用。把策略與買入後持有的每日權益畫在同張圖上，用同一日期和金額刻度。
4. 跑 `cargo test` 核對至少一筆買入、一筆賣出及期末價值。再關掉程式，從原始資料重跑，確認能得到相同的表與圖。

這份 CSV 把第 81 課的六筆收盤價補上開盤價，並加上第七個交易日。用它從均線開始算，核對第 5 天買入、第 7 天賣出。兩組的期末權益應重現前面的 15 與 18。

```text
date,open,close
2025-01-02,4,4
2025-01-03,4,2
2025-01-06,2,2
2025-01-07,5,6
2025-01-08,6,6
2025-01-09,5,2
2025-01-10,3,3
```

---

## 帶得走的觀念

- **先交代一列代表什麼。** 回合、死亡事件、交易日各有自己的識別方式。清理時留下刪掉的筆數，保留真實的零。
- **每個數字有自己的分母。** 死亡場次、通關時間和經過次數各回答一個問題。圖表也要留下刻度、圖例和缺值。
- **按資料可取得的順序操作。** 鄰近兩筆數字可以做成訊號，模擬交易則要等下一個可成交的時點。記下現金的每次變動才有辦法對帳。
- **讓計算可以從原始資料重做。** 留下資料來源、清理規則、計算和畫圖順序，用手算小表和測試守住這些約定。換一種工具或語言，一樣能沿這個順序工作。

這條路線用 Rust 的結構保存欄位，用 `Option` 表示缺值、`Result` 表示失敗，並讓 Cargo 負責重跑測試。

---

## 下一站

完成 Ferris Step 後，可以用 **Bevy** 把卡比巴拉的關卡擴成正式遊戲，逐步接回技能樹、裝備和幻化。如果想在視覺編輯器裡擺放平台，也可以試 **Godot 搭配 Rust**。

想繼續做分析，可以換成自己匯出的遊戲測試紀錄，或找有欄位說明與授權的公開資料。挑一個能手算的小片段，從第 75 課的讀取流程一路重跑到圖表，留下別人也能核對的作品。
