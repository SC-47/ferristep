## 同一張購物單，從兩個方向讀

單價 120 元的茶折 10 元，80 元的杯子照原價，已取消的 200 元商品免收。要重算這張單，可以讓每筆商品回答「我應收多少」。把資料和可對它執行的操作組在一起，是物件導向（OOP）的一個起點。

```rust
struct Item { price: i32, cancelled: bool }

impl Item {
    fn charge(&self) -> i32 {
        if self.cancelled { 0 }
        else if self.price >= 100 { self.price - 10 }
        else { self.price }
    }
}

fn main() {
    let tea = Item { price: 120, cancelled: false };
    println!("{}", tea.charge());
}
```

`tea` 保存兩個欄位，`charge` 借讀這筆資料來求金額。再換個方向問：知道單價後，算折後價還需要讀哪一欄？把計算的輸入縮到只剩必要的資料，就能拆出一條可單獨驗算的規則。

---

## 把規則當成值

先算一件確定要買的商品。`net` 只讀傳入的單價，相同輸入給相同結果，也沒有改動外界。這樣的函式稱為**純函式**。若在這裡發折價券，每次試算都會多發一張。把發券留在結帳確認之後，試算便能重做。

```rust
fn net(price: i32) -> i32 {
    if price >= 100 { price - 10 } else { price }
}

fn subtotal(price: i32, rule: fn(i32) -> i32) -> i32 {
    rule(price)
}

fn main() {
    let rule = net;
    println!("兩件共 {} 元", subtotal(120, rule) + subtotal(80, rule));
}
```

`net` 是可以傳遞的規則，`net(120)` 才是金額。收下函式再使用它的 `subtotal` 是高階函式。把交給它的規則換成原價，就能保留同一段呼叫流程。

---

## 篩選、換算、累計

把購物單看成一串輸入。先保留未取消的項目，再把每筆換成折後金額，最後從零開始累加。用小函式描述這些轉換，再把轉換組合起來，是函數式設計（FP）的一種做法。原始單價一直保留著，重新試算時不會再折一次。

```rust
fn main() {
    let items = [(120, false), (80, false), (200, true)];
    let total = items.iter()
        .filter(|item| !item.1)
        .map(|item| if item.0 >= 100 { item.0 - 10 } else { item.0 })
        .fold(0, |sum, price| sum + price);
    println!("{total}");
}
```

`.0` 是一筆資料的單價，`.1` 是取消標記。`fold` 需要金額才向前取值：第一筆算出 110，第二筆把累計推到 190，第三筆過不了篩選。若全部取消，就留下起始值 0。

> ⚠️ 直覺陷阱
>
> 看到 JavaScript 陣列的 `map`，你可能會預期立刻得到一整排折後價。Rust 的迭代器在這一步只保存轉換規則，因為元素由下游逐筆索取。若沒有消費者，折扣函式一次也不會執行。

---

## 讓資料列出規則的可能形狀

優惠只有兩種：原價，或折掉指定金額。可以先寫出資料的形狀，再讓一個計價函式分別處理。把欄位組在一起、把幾種形狀列為擇一，這兩種組織資料的方法構成了代數資料型別（ADT）的基礎。

```rust
enum Deal { Regular, Less(i32) }

fn price(base: i32, deal: Deal) -> i32 {
    match deal {
        Deal::Regular => base,
        Deal::Less(amount) => (base - amount).max(0),
    }
}

fn main() {
    println!("{} / {}", price(80, Deal::Regular), price(80, Deal::Less(10)));
}
```

模式 `Deal::Less(amount)` 同時做兩件事：辨認這一種方案，取出它專有的折抵金額。原價分支根本沒有金額可取。若加入「第二件半價」，哪個計算必須重新考慮？目前這個 `match` 會因為漏掉新分支而無法編譯。

---

## 從結果反查需要的輸入

收據要分別印「原價」和「實收」。請追一件 120 元商品走過計算：輸入的單價仍是 120，轉換產生的金額是 110。兩個數字都在，才算得出省了 10 元。如果直接把原單價覆寫成 110，再試算一次就可能又折 10 元。

在這份設計中，商品可以有方法，方法也可以呼叫純函式。決定怎麼拆之前，先替每一步寫下輸入、輸出，以及它是否會改變外界。發券需要知道交易已經成立，試算只需要商品和規則。這條界線比用了幾個點號更能決定哪些地方可以反覆執行。
