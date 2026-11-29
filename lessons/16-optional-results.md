## 有裝備，或空著

卡比巴拉暫時脫下溫泉毛巾披風，披風欄現在是空的。Rust 已經準備好一種表示有無的列舉 `Option`，可以直接寫 `Some(值)` 表示有，寫 `None` 表示沒有。`Option<String>` 的角括號裡填的是「有值時裝的型別」。

```rust
fn show_cloak(cloak: Option<String>) {
    match cloak {
        Some(name) => println!("披風欄：{name}"),
        None => println!("披風欄空著"),
    }
}

fn main() {
    show_cloak(Some(String::from("溫泉毛巾披風")));
    show_cloak(None);
}
```

第 15 課用樣式從復活狀態取出秒數。這次用同樣的方法從 `Some` 取出裝備名稱。

> ⚠️ 直覺陷阱
>
> 強化等級可以還沒填，也能明白填 0。`u32` 是只存零和正數的整數型別，適合記這個等級。用 `Option<u32>` 記等級時，`None` 表示還沒填，`Some(0)` 表示填了 0。

---

## 讀數字可能失敗

商店讓玩家用文字輸入橘之鏢的強化等級。`text.parse()` 試著把文字讀成指定型別。第 12 課的 `as` 把一種數字轉成另一種數字，這裡需要依照字元讀出數字，還要處理讀不出來的情況。

`Result` 是另一種已經準備好的列舉。`Result<u32, ParseIntError>` 表示成功時以 `Ok(數字)` 交回 `u32`，失敗時以 `Err(錯誤)` 交回整數讀取的錯誤。開頭的 `use` 那行讓程式可以用短名字 `ParseIntError` 指 Rust 提供的這個型別。冒號後的型別告訴 `parse` 要讀成哪種數字。

```rust
use std::num::ParseIntError;

fn main() {
    for text in ["0", "3", "橘子"] {
        let level: Result<u32, ParseIntError> = text.parse();
        match level {
            Ok(number) => println!("強化等級 {number}"),
            Err(error) => println!("讀不到等級：{error}"),
        }
    }
}
```

先猜「0」和「橘子」各會走哪個分支。若把 `match` 換成 `let number = level.unwrap();`，成功時數字會交給 `number`，失敗時程式會中止。`Option` 的 `unwrap()` 遇到 `None` 也會中止。留給已確認一定有值或成功的地方，或刻意要求成功的測試。玩家的輸入在這裡交給 `match` 處理。

---

## 用問號提早交回錯誤

商店讀到等級後，會在 6 枚金幣的基礎上，每級多收 2 枚。這裡用能裝更大非負整數的 `u64` 算價格，讓所有 `u32` 的等級都算得下。

讀取的結果後面接 `?`，成功時就取出 `Ok` 裡的數字繼續做。遇到 `Err` 就像第 06 課的 `return` 一樣提早離開，把同一型別的錯誤交回呼叫者。

```rust
use std::num::ParseIntError;

fn quote(text: &str) -> Result<u64, ParseIntError> {
    let level: u32 = text.parse()?;
    Ok(6 + 2 * level as u64)
}

fn main() {
    match quote("3") {
        Ok(coins) => println!("要 {coins} 枚金幣"),
        Err(error) => println!("請重填等級：{error}"),
    }
}
```

> ⚠️ 直覺陷阱
>
> 問號看起來像是在問「要不要用預設值」。把 `"3"` 改成 `"橘子"` 再執行。`quote` 把錯誤交給 `main`，算價格的那行沒有執行。

---

## 自己試試

完成 `read_level`。輸入用 `Option<&str>` 表示有填或沒填。沒填就回傳 `Ok(None)`。有填就試著讀數字，用 `?` 提早交回錯誤，成功時回傳 `Ok(Some(數字))`。外層的 `Result` 回答讀取有沒有出錯，內層的 `Option` 回答有沒有等級。若玩家送來 `Some("")`，這裡視為有填一段讀不成數字的文字。

```exercise
use std::num::ParseIntError;

fn read_level(input: Option<&str>) -> Result<Option<u32>, ParseIntError> {
    todo!()
}
```

```check
fn main() {
    assert_eq!(read_level(None), Ok(None));
    assert_eq!(read_level(Some("0")), Ok(Some(0)));
    assert_eq!(read_level(Some("4")), Ok(Some(4)));
    for input in ["橘子", "", "-1"] {
        let failed = match read_level(Some(input)) {
            Err(_) => true,
            Ok(_) => false,
        };
        assert_eq!(failed, true);
    }
}
```

```solution
use std::num::ParseIntError;

fn read_level(input: Option<&str>) -> Result<Option<u32>, ParseIntError> {
    match input {
        None => Ok(None),
        Some(text) => {
            let level: u32 = text.parse()?;
            Ok(Some(level))
        }
    }
}
```
