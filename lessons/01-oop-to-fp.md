## 結帳規則可以單獨測嗎？

市集要算購物車總額。每件商品用整數元計價，單價滿 100 元折 10 元，已取消的商品不計。購物車裡有 120、80、已取消的 200 元三件商品。先用紙算一次：110 加 80，共 190 元。

把「一件商品折後多少」抽出來。C# 可以把規則存進委派：

```csharp
Func<int, int> net = price => price >= 100 ? price - 10 : price;
```

JavaScript 也可以替這個函式取名，稍後才呼叫：

```javascript
const net = price => price >= 100 ? price - 10 : price;
```

這就是**函式也是值**：可以把規則存起來，當作參數交給別的函式。這個規則還是**純函式**：給它 120 永遠得到 110，沒有修改商品，也沒有讀時鐘或寫帳本。若它每被呼叫一次就發一張折價券，重算總額便會重複發券。把這類副作用留到確認結帳時才做，測試單價就只需要輸入與預期結果。

---

## C#：商品提供方法，購物車負責加總

在物件導向（OOP）的寫法裡，可以問每件商品「你要收多少？」。商品保管價格與取消狀態，購物車走訪商品並呼叫方法。以下類別採用 C# 的主要建構函式：

```csharp
class Item(int price, bool cancelled)
{
    public int Charge() => cancelled ? 0 : (price >= 100 ? price - 10 : price);
}

class Cart(params Item[] items)
{
    public int Total()
    {
        int sum = 0;
        foreach (var item in items) sum += item.Charge();
        return sum;
    }
}
```

在呼叫端，`new Cart(new Item(120, false), new Item(80, false), new Item(200, true)).Total()` 得到 190。折扣藏在商品的方法裡，購物車只認得 `Charge()`。

JS 若用一般物件存商品，也能用一個迴圈結帳。把同樣三件商品傳給這個函式，累計金額先變成 110，再變成 190，最後一件跳過：

```javascript
function totalOf(items) {
  let total = 0;
  for (const item of items) {
    if (item.cancelled) continue;
    total += item.price >= 100 ? item.price - 10 : item.price;
  }
  return total;
}
```

下一頁把這個迴圈裡的三個決定分開：「哪些要收」、「每件多少」、「如何合計」。

---

## JavaScript 與 LINQ：把迴圈拆成三個問題

```javascript
const items = [
  { price: 120, cancelled: false }, { price: 80, cancelled: false },
  { price: 200, cancelled: true }
];
const net = p => p >= 100 ? p - 10 : p;
const total = items.filter(i => !i.cancelled)
                   .map(i => net(i.price))
                   .reduce((sum, amount) => sum + amount, 0);
```

`filter` 篩出前兩件，`map` 把它們轉成金額 110、80，`reduce` 從 0 起算，依序得到 110、190。空車會留下起始值 0。這是一種函數式（FP）寫法：用小函式描述資料如何轉換，再把它們組合起來。這裡的**不可變性**是指計算過程保留原始商品與單價，再算一次仍會得到 190。JS 的 `const` 只固定綁定，物件欄位仍可能被改寫。

用 C# 的具名元組表示同樣三件商品，LINQ 的順序完全相同：

```csharp
(int Price, bool Cancelled)[] items = { (120, false), (80, false), (200, true) };
var total = items.Where(i => !i.Cancelled)
                 .Select(i => i.Price >= 100 ? i.Price - 10 : i.Price)
                 .Aggregate(0, (sum, amount) => sum + amount);
```

若把三步寫回迴圈，每一圈依序問「保留嗎」、「換成什麼」、「怎麼更新累計」。C# 的 Where／Select／Aggregate 就分別對應 filter／map／reduce。JavaScript 陣列的前兩步會各自產生新陣列，LINQ to Objects 的 Where 和 Select 則能等到 Aggregate 取值才處理。

---

## 折扣多一種，哪幾處需要改？

假設下一季新增「折固定金額」與「原價」兩種方案。在類別階層裡，可以替每種折扣做子類別並覆寫計價方法；若要集中做報表，常用型別 switch，或讓每個子類別呼叫訪問者（Visitor）對應的方法。

另一種安排是先列出資料的形狀。每筆折扣**擇一**為原價或折抵；折抵這一種才**帶有**金額。這種用「擇一」和「欄位組合」描述資料的型別稱為代數資料型別（ADT）。**模式比對**同時挑選形狀、取出其中的欄位。先用 C# 的 record 與 switch 運算式讀一次：

```csharp
abstract record Deal;
record Regular() : Deal;
record Less(int Amount) : Deal;

class Pricing
{
    public static int Net(int price, Deal deal) => deal switch
    {
        Regular _ => price,
        Less(var amount) => Math.Max(0, price - amount),
        _ => throw new ArgumentOutOfRangeException(nameof(deal))
    };
}
```

C# 的一般基底類別還可能有別的衍生類別。下一課會用 Rust 的 enum 明列所有形狀，漏處理其中一種就能在編譯時發現。

---

## 讓條件本身交出金額

陳述式安排動作，例如 C# 的 `return amount;` 讓函式返回。運算式會產生值，例如 JS 的 `price >= 100 ? price - 10 : price`。Rust 的 `if` 本身就是運算式；走到哪個分支，就取那個區塊末尾的值。

```rust
fn net(price: i32) -> i32 {
    if price >= 100 { price - 10 } else { price }
}

fn main() {
    assert_eq!(net(100), 90);
    println!("兩件共 {} 元", net(120) + net(80));
}
```

| C# / JS 會怎麼做 | Rust 為什麼不同 |
| --- | --- |
| 用條件運算式算出折後價，再交給加總。 | if 的兩個分支也能直接產生金額。末尾加上分號會捨棄該值，無法滿足整數回傳型別。 |
