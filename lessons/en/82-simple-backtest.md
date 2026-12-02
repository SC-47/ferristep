## Spot it at today's close, trade at tomorrow's open

A **backtest** runs a set of rules over a stretch of history and simulates the trades that would have happened, in time order. The stock prices here are made up. This is a coding exercise, so please don't treat it as investment advice. A backtest can't predict future results.

This lesson starts with 20 in cash and holds at most one share at a time. You can't borrow money or sell a share you don't hold. An up signal tries to buy one share, and a down signal tries to sell the one share in hand. Every successful trade costs a fixed fee of 1, and all amounts are whole-number units. Each signal is tried only once. The simulation assumes the trade price is exactly the next trading day's opening price.

| Trading day | Open | Close | Signal known only at the close | Action at the open |
| --- | ---: | ---: | --- | --- |
| 4 | 5 | 6 | Up | None |
| 5 | 6 | 6 | Wait | Buy one share |
| 6 | 5 | 2 | Down | None |
| 7 | 3 | 3 | Wait | Sell one share |

> ⚠️ Intuition trap
>
> If you decide “up” from day 4's closing price and then buy at day 4's opening price, you're using something you only learned later in the morning. If the signal appears on the last day, this stretch of data has no next open to trade at.

---

## Balance the books every day

Each day, record the remaining cash, the number of shares held, the total fees so far, and the **equity**. Equity is cash plus “shares × that day's closing price”. This way of counting values the one share you still hold at the end. Unless a sale was actually simulated, there's no extra selling fee at the end.

| Trading day | Cash change | Cash | Shares | Total fees | Closing equity |
| --- | ---: | ---: | ---: | ---: | ---: |
| 4 | 0 | 20 | 0 | 0 | 20 |
| 5 | −6 −1 | 13 | 1 | 1 | 19 |
| 6 | 0 | 13 | 1 | 1 | 15 |
| 7 | +3 −1 | 15 | 0 | 2 | 15 |

Adding it back up trade by trade, ending equity should equal “starting cash − total buy prices + total sell prices − total fees + value of shares held at the end”. For the table above, that's `20 − 6 + 3 − 2 + 0 = 15`. If you only simulated up to day 6, you'd have `20 − 6 + 0 − 1 + 2 = 15`, with one share still held. Both results come to the same amount, but the cash and shares on the books are different.

Press **Ctrl+R** to check the books for day 6, when one share is still held. The two formulas split the accounts differently, but the numbers they produce should match.

```rust
fn main() {
    let cash = 13;
    let shares = 1;
    let close = 2;
    let equity = cash + shares * close;

    let from_trades = 20 - 6 - 1 + close;
    assert_eq!(equity, from_trades);
    println!("Day 6 closing equity {equity}");
}
```

For a comparison, you can simulate **buy and hold** on the same data. Buy one share at day 1's open (say it's 4), pay the same fee of 1, then hold it and value it on day 7. Ending equity is `20 − 4 − 1 + 3 = 18`. Both groups have the same starting amount, share limit, and ending valuation day.

---

## Try it yourself

`days` reads a made-up CSV that's sorted by date and uses small amounts. The `up`/`down` in the third column is the signal obtained after **that day's close**, and `wait` means no trade request. Finish `backtest` so it returns the books at each day's close. Update cash, shares, total fees, and equity as on the previous page. A buy must be affordable at the opening price plus the fee. If a sale's proceeds after the fee would leave cash negative, skip that trade. Press **Ctrl+R** to check. The check also uses the trade amounts to account for ending equity.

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

## Project — Hand over an analysis that can be rerun

1. Keep the game records and the stock price sample in your own Cargo project, and explain what each row records. Run from the raw CSV through the cleaning report, and verify that the counts add up.
2. Use the game data to produce a death heatmap and a weapon comparison table. Leave one cell that can be calculated by hand, along with the runs with a death and the total runs. Run everything once from an empty state in Jupyter, so the next person can check in the same order.
3. Use the made-up stock prices to produce the closing prices, moving averages, and crossover signals, then produce a trade table. Add the signal date, trade date, opening price, and fee to the trade table. Draw the strategy's daily equity and buy and hold on the same chart, with the same dates and amount scale.
4. Run `cargo test` to check at least one buy, one sell, and the ending value. Then close the program and rerun from the raw data, to confirm you get the same tables and charts.

This CSV takes lesson 81's six closing prices, adds opening prices, and adds a seventh trading day. Use it to start calculating from the moving averages, and check the buy on day 5 and the sell on day 7. The two groups' ending equity should reproduce the 15 and 18 from earlier.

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

## What you can take with you

- **Say what a row stands for first.** Rounds, death events, and trading days each have their own way of being identified. When you clean data, keep the count of what you removed, and keep real zeros.
- **Every number has its own denominator.** Runs with a death, clear times, and the number of passes each answer one question. Charts should also keep their scale, legend, and missing values.
- **Work in the order the data could be known.** Two neighboring numbers can make a signal, but simulated trading has to wait for the next time a trade is possible. Write down every change in cash so the books can be reconciled.
- **Make the calculation redoable from the raw data.** Leave the data source, the cleaning rules, and the order of calculating and drawing, and guard those agreements with small hand-calculated tables and tests. If you switch to another tool or language, you can work in the same order.

This route used Rust structs to store fields, `Option` for missing values and `Result` for failures, and let Cargo rerun the tests.

---

## What's next

After finishing Ferris Step, you can use **Bevy** to grow Capybara's stage into a full game, bringing back the skill tree, gear, and transmog step by step. If you'd like to place platforms in a visual editor, you can also try **Godot with Rust**.

To keep going with analysis, swap in game test records you've exported yourself, or find public data that has column descriptions and a license. Pick a small piece you can calculate by hand, rerun everything from lesson 75's reading flow all the way to the charts, and leave behind work that others can check too.
