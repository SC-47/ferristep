## 同一台收銀機，這次換 Rust

沿用單價滿百折十、取消品項不計的規則。Rust 的 `struct` 把欄位放在一起，`impl` 把方法加到這個型別上。`&self` 表示方法暫時借看這一件商品，所以第二次結帳還可以使用同一張清單。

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

若每件商品能選擇不同方案，可以寫成「商品**有一個**方案」。Rust 的 struct 沒有類別繼承；把其他型別放入欄位，再把工作交給欄位的方法，便是組合。以下把上一頁的固定規則抽出來，讓一般品和滿額優惠品可以放進同一張清單。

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

這裡的 enum 把方案列全，每種還能有自己的欄位。第一個滿額分支除了檢查形狀，還檢查門檻；第二個接住未滿額的品項。若明天加上買一送一，編譯器會請你補上它的計價方式。這和替商品建立一整排子類別的維護方式不同。

---

## 收銀機只需要「可以比較」這個能力

C# 用 interface 說明共同行為；介面可以給方法預設實作。Rust 的 trait 也能列出必要方法與有函式本體的預設方法，實作型別可以覆寫預設行為。兩者都讓呼叫端依賴能力，資料欄位由各型別自行安排。

在 C# 中，只要求 T 能排序，就能為許多型別共用這個方法：

```csharp
static T Lower<T>(T a, T b) where T : IComparable<T>
    => a.CompareTo(b) <= 0 ? a : b;
```

Rust 用 **trait bound** 寫出型別參數必須具備的能力。標準 trait `Ord` 表示值可以全序比較；編譯器依這項約束允許函式使用 `<=`。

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

| C# / JS 會怎麼做 | Rust 為什麼不同 |
| --- | --- |
| C# 的泛型約束保證能呼叫 CompareTo；JS 常在呼叫時才發現缺少方法。 | 泛型函式只能依賴約束所保證的操作。傳入缺少 Ord 的型別時，呼叫點就通不過檢查。 |
| C# 常讓不同類別實作同一介面。 | 可擴充的一組實作用 trait；若規格列出了有限幾種形狀，enum 讓每個分支都能被檢查。 |

---

## 收據想加一行「您省下多少」

假設市集開放攤商自行定價。與其在中央列舉每一種方案，也可以要求攤商提供「原價」與「應收價」兩個操作。C# 的介面能根據這兩項資料提供一個預設方法：

```csharp
interface IPriced
{
    int Price();
    int Net();
    int Saved() => Price() - Net();
}
```

在 Rust 裡，只有簽名的兩項方法是實作者必須填的空格。`saved` 有本體，可以直接沿用。收據透過共同的 trait 就能印出折抵金額：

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
