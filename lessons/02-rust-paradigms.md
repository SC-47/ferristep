## 一筆商品，兩種操作

收銀機要留著商品清單供客人核對。算總額只需要讀它。本例單價滿百折十，取消品項不計。Rust 的 `struct` 把欄位放在一起，`impl` 把方法加到這個型別上。`&self` 表示方法暫時借看這一件商品，所以第二次結帳還可以使用同一張清單。

```rust
struct Item { price: i32, cancelled: bool }

impl Item {
    fn net(&self) -> i32 {
        if self.price >= 100 { self.price - 10 } else { self.price }
    }
}

fn total(items: &[Item]) -> i32 {
    items.iter().filter(|i| !i.cancelled).map(Item::net).sum()
}

fn main() {
    let cart = [
        Item { price: 120, cancelled: false },
        Item { price: 80, cancelled: false },
        Item { price: 200, cancelled: true },
    ];
    assert_eq!(total(&cart), 190);
    println!("應收 {} 元", total(&cart));
}
```

跟著那件 200 元商品走一遍：篩選就把它略過，其餘兩件各自呼叫方法，最後由 sum 加總。方法與資料轉換可以出現在同一行。要臨時取消第一件商品，原程式得先把宣告改成 `let mut cart`，才可以寫 `cart[0].cancelled = true`。可變性在這個綁定上明確選用。

---

## 商品有一個折扣方案

若每件商品能選擇不同方案，可以寫成「商品**有一個**方案」。把方案當成商品的一個欄位，移動商品就會連方案一起移動。這種用較小的型別構成較大值的做法稱為組合。以下把上一頁的固定規則抽出來，讓一般品和滿額優惠品可以放進同一張清單。

```rust
enum Deal { Regular, AtLeast { threshold: i32, off: i32 } }
struct Item { price: i32, deal: Deal }

impl Item {
    fn net(&self) -> i32 {
        match &self.deal {
            Deal::Regular => self.price,
            Deal::AtLeast { threshold, off } if self.price >= *threshold =>
                (self.price - *off).max(0),
            Deal::AtLeast { .. } => self.price,
        }
    }
}

fn main() {
    let tea = Item { price: 120, deal: Deal::AtLeast { threshold: 100, off: 10 } };
    let cup = Item { price: 80, deal: Deal::Regular };
    println!("兩件共 {} 元", tea.net() + cup.net());
}
```

這裡的 enum 把方案列全，每種還能有自己的欄位。第一個滿額分支除了檢查形狀，還檢查門檻；第二個接住未滿額的品項。若明天加上買一送一，編譯器會請你補上它的計價方式。

---

## 收銀機只需要「可以比較」這個能力

拿兩個值挑出較小的一個，挑選的過程只需要大小順序。若函式接受任意型別，編譯器憑什麼允許它使用 `<=`？宣告 `T: Ord` 會把範圍縮到具備全序比較能力的型別。寫在型別參數上的這項要求叫 trait bound。

```rust
fn lower<T>(a: T, b: T) -> T
where
    T: Ord,
{
    if a <= b { a } else { b }
}

fn main() {
    println!("較便宜的單價：{}", lower(120, 80));
}
```

兩個參數都按值進入函式，比較時只需借讀。選中的值交回呼叫者，另一個留在函式裡清理。能力約束回答能做什麼，參數與回傳型別則說明資料怎麼進出。

> ⚠️ 直覺陷阱
>
> 寫慣 JavaScript，你可能會以為只要這次傳入的值剛好能比較，函式就能省略約束。Rust 會根據簽名檢查整個泛型本體，因為它必須對所有允許傳入的型別都成立。

---

## 收據想加一行「您省下多少」

假設市集開放攤商自行定價。與其在中央列舉每一種方案，也可以要求攤商提供「原價」與「應收價」兩個操作。把這兩項操作寫進 `Priced`。只要能取得這兩個數字，收據就能用減法算出節省金額，因此第三個操作可以直接提供預設實作。

```rust
trait Priced {
    fn price(&self) -> i32;
    fn net(&self) -> i32;
    fn saved(&self) -> i32 { self.price() - self.net() }
}

struct Tea { price: i32 }
impl Priced for Tea {
    fn price(&self) -> i32 { self.price }
    fn net(&self) -> i32 {
        if self.price >= 100 { self.price - 10 } else { self.price }
    }
}

fn main() {
    let tea = Tea { price: 120 };
    println!("您省下 {} 元", tea.saved());
}
```

Tea 只提供兩個數字，預設方法就能算出 10。若其他攤位要用不同方式呈現節省金額，可在自己的 impl 裡覆寫 saved。這裡共享的是計算方式，每個型別仍自己決定欄位。
