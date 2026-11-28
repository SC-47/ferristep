## 買入、查看、穿戴

卡比巴拉買下橘之鏢。第 08 課少收的 2 枚金幣仍然算數。先在紙上畫一格放裝備名稱。每次呼叫時，寫下有誰能讀，並用箭頭標出主人。

```rust
fn buy(name: String) -> String {
    name
}

fn view_price(name: &str, price: i32) -> i32 {
    println!("查看 {name}");
    price - 2
}

fn wear(name: String) -> String {
    println!("穿戴 {name}");
    name
}

fn main() {
    let shop = String::from("草地商店的橘之鏢");
    let bag = buy(shop);
    let first = view_price(&bag, 8);
    let second = view_price(&bag, 8);
    let worn = wear(bag);
    println!("兩次查看結果 {first} 枚、{second} 枚");
    println!("卡比巴拉穿著 {worn}");
}
```

| 步驟 | 堆疊上的主人 | 堆積上的名稱 |
| --- | --- | --- |
| 買下 | `shop` → `buy` 的 `name` → `bag` | 同一份 |
| 查看兩次 | 仍是 `bag`，每次呼叫借一段 `&str` | 同一份 |
| 穿戴 | `bag` → `wear` 的 `name` → `worn` | 同一份 |
| `main` 結束 | 由 `worn` 負責收回 | 空間已收回 |

第 06 課的呼叫從參數接到資料開始，回傳後結束。這裡看參數型別，就能分辨名稱是交接給參數，還是借到這次查看結束。

---

## 查看要借，穿戴才交接

下面把查看的參數寫成 `String`。按 **Ctrl+R**，沿著行號找出哪次呼叫交出了裝備，哪次呼叫還需要它。

```should_fail
fn view_price(name: String) {
    println!("{name} 要 6 枚金幣");
}

fn main() {
    let bag = String::from("草地商店的橘之鏢");
    view_price(bag);
    let worn = bag;
    println!("穿戴 {worn}");
}
```

> ⚠️ 直覺陷阱
>
> 看到搬移錯誤時，可能想在呼叫時加上 `.clone()`，覺得遊戲裡還是只有原來那一件。複製會多出一份獨立的裝備名稱。若用它表示另一件裝備，就會多算一件。這次查看只需要讀，改用 `name: &str` 和 `view_price(&bag)`，原本那一份就能留在背包，之後再交給角色。

---

## 帶得走的觀念

資料有使用期限。把一份資料複製出兩份後，各自改動會影響各自的副本。一起使用同一份資料時，要弄清楚誰可以讀、誰可以改，以及何時可以收回。

別的程式語言也會遇到這些問題。Rust 用所有權和借用在編譯時檢查一部分，例如搬移後還用原來的名字，或借來改的同時仍有人在讀。第 11 課的借來文字和第 12 課的切片，都能讓函式只看它需要的那段資料。

---

## 專案｜一件裝備的旅程

在下方同一份程式裡補完購買、查看、穿戴和交還。假設金幣足夠，傳入的 `price` 已經是結算後的金額。交還只把裝備放回商店，這次先不退款。

- `buy` 用借來的修改權從錢包 `coins` 扣掉 `price`，再把裝備名稱交回給背包。
- `view_price` 顯示借來的名稱，再交回 `price`。
- `wear_and_return` 收下名稱讓卡比巴拉穿戴，顯示名稱後再把原值交回。

最後在 `journey` 填入這三次呼叫。在紙上畫出 `shop` 到 `bag`，再經過角色到 `returned_to_shop` 的路。在哪一步只有借來看？回傳之後，要到哪裡才會收回名稱？按 **Ctrl+R** 核對名稱、實付金額和交還結果。

```exercise
fn buy(name: String, price: i32, coins: &mut i32) -> String {
    todo!()
}

fn view_price(name: &str, price: i32) -> i32 {
    todo!()
}

fn wear_and_return(name: String) -> String {
    todo!()
}

fn journey(shop: String, price: i32, coins: &mut i32) -> String {
    let bag: String = todo!();
    let shown: i32 = todo!();
    assert_eq!(shown, price);
    let returned_to_shop: String = todo!();
    returned_to_shop
}
```

```check
fn main() {
    let mut coins = 12;
    let shop = String::from("草地商店的橘之鏢");
    let returned_to_shop = journey(shop, 6, &mut coins);
    assert_eq!(coins, 6);
    assert_eq!(returned_to_shop, "草地商店的橘之鏢");
    assert_eq!(view_price(&returned_to_shop, 6), 6);

    let returned_to_shop = journey(String::from("溫泉毛巾披風"), 4, &mut coins);
    assert_eq!(coins, 2);
    assert_eq!(returned_to_shop, "溫泉毛巾披風");
    assert_eq!(view_price(&returned_to_shop, 4), 4);
}
```

```solution
fn buy(name: String, price: i32, coins: &mut i32) -> String {
    *coins = *coins - price;
    name
}

fn view_price(name: &str, price: i32) -> i32 {
    println!("查看 {name}");
    price
}

fn wear_and_return(name: String) -> String {
    let worn = name;
    println!("卡比巴拉穿戴 {worn}");
    worn
}

fn journey(shop: String, price: i32, coins: &mut i32) -> String {
    let bag = buy(shop, price, coins);
    let shown = view_price(&bag, price);
    assert_eq!(shown, price);
    let returned_to_shop = wear_and_return(bag);
    returned_to_shop
}
```

---

## 自己試試

在 `outfit` 裡把商店的名稱交給 `buy`，用 `bag` 接回。接著借同一個 `bag` 查看兩次，分別記到借來改的 `first` 和 `second`。最後把名稱交給 `wear`，讓它把穿戴次數加 1，再把名稱交回。用 `outfit` 的最後一行把名稱交給角色。

```exercise
fn buy(name: String) -> String {
    name
}

fn view_price(name: &str, price: i32) -> i32 {
    println!("查看 {name}");
    price - 2
}

fn wear(name: String, times: &mut i32) -> String {
    *times = *times + 1;
    name
}

fn outfit(shop: String, price: i32, first: &mut i32, second: &mut i32, times: &mut i32) -> String {
    todo!()
}
```

```check
fn check_outfit(name: &str, price: i32, expected: i32) {
    let mut first = 0;
    let mut second = 0;
    let mut times = 0;
    let worn = outfit(String::from(name), price, &mut first, &mut second, &mut times);
    assert_eq!(worn, name);
    assert_eq!(first, expected);
    assert_eq!(second, expected);
    assert_eq!(times, 1);
}

fn main() {
    check_outfit("草地商店的橘之鏢", 8, 6);
    check_outfit("溫泉毛巾披風", 5, 3);
}
```

```solution
fn buy(name: String) -> String {
    name
}

fn view_price(name: &str, price: i32) -> i32 {
    println!("查看 {name}");
    price - 2
}

fn wear(name: String, times: &mut i32) -> String {
    *times = *times + 1;
    name
}

fn outfit(shop: String, price: i32, first: &mut i32, second: &mut i32, times: &mut i32) -> String {
    let bag = buy(shop);
    *first = view_price(&bag, price);
    *second = view_price(&bag, price);
    wear(bag, times)
}
```
