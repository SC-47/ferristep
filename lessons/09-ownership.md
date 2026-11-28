## 跟著同一把劍走

卡比巴拉要把商店的柳木短劍放進背包，再穿戴到身上。這一課先用一個 `String` 代表這件裝備。**所有權**決定誰能把資料交出去，以及誰最後負責收回它。擁有資料的名字就是它目前的**主人**。

```rust
fn equip(gear: String) -> String {
    println!("穿戴 {gear}");
    gear
}

fn main() {
    let shop = String::from("草地商店的柳木短劍");
    let bag = shop;
    let worn = equip(bag);
    println!("卡比巴拉穿著 {worn}");
}
```

把所有權交給另一個名字叫**搬移**。在紙上用一格畫堆積上的文字，用箭頭連到這一刻的主人。

| 做到哪一步 | 堆疊上的主人 | 原位置 |
| --- | --- | --- |
| 商店準備好裝備 | `shop` | |
| ① `let bag = shop` | `bag` | `shop` 不能再用 |
| ② 呼叫 `equip(bag)` | `gear` | `bag` 不能再用 |
| ③ 回傳給 `worn` | `worn` | `equip` 這一層結束 |
| `main` 結束 | `worn` 離開範圍 | 堆積上的文字收回 |

> ⚠️ 直覺陷阱
>
> 帳上多了一個名字，看起來像多了一把劍。順著三次交接看，堆積上始終是原來那串文字。最後由 `worn` 負責收回。

---

## 原來的名字還能用嗎？

按 **Ctrl+R**。找出診斷裡哪一行交出裝備，哪一行試著從原處再拿一次。

```should_fail
fn main() {
    let shop = String::from("草地商店的柳木短劍");
    let bag = shop;
    println!("背包裡有 {bag}");
    println!("商店還有 {shop}");
}
```

> ⚠️ 直覺陷阱
>
> 商店剛剛有貨，很容易順手用原來的名字找裝備。第 3 行已經交給 `bag`。第 5 行再用 `shop` 時，編譯器會報 `E0382`。要顯示這件裝備，就讀目前的主人 `bag`。

---

## 小數值可以直接複製

回想第 02 課的指定。等號先取右邊的值，再交給左邊。對 `i32` 這種小值，Rust 會直接複製。兩個名字可以繼續各用自己的數字。

```rust
fn main() {
    let price: i32 = 8;
    let receipt_price = price;
    println!("標價 {price}，收據上寫 {receipt_price}");
}
```

把 `price` 改成 6，再猜猜收據上會填多少。

---

## 需要兩份文字時才做副本

用 `shop.clone()` 可以明白要求替 `shop` 裡的文字做一份**副本**。名字後接點和括號，表示對這個值做括號前寫的動作。這裡 `clone()` 會另外配置空間，讓兩份名稱各有自己的主人。

```rust
fn main() {
    let shop = String::from("草地商店的柳木短劍");
    let sign = shop.clone();
    println!("原名稱 {shop}");
    println!("展示牌名稱 {sign}");
}
```

展示牌要留自己的文字時可以複製。沿著第一頁的裝備交接走時，只要搬移原來那一份。

---

## 自己試試

完成兩個接手函式。先讓 `put_in_bag` 原樣交回收到的名稱。再讓 `equip` 在原名稱後面加一次「（已穿戴）」，然後交回它。`name.push_str("（已穿戴）")` 會把括號內的文字接到 `name` 的尾端，所以參數已經加上 `mut`。

最後在 `outfit` 依序呼叫兩個函式。第二個接手的是第一個回傳的值。按 **Ctrl+R** 核對不同裝備的原名稱和標記。

```exercise
fn put_in_bag(name: String) -> String {
    todo!()
}

fn equip(mut name: String) -> String {
    todo!()
}

fn outfit(shop: String) -> String {
    todo!()
}
```

```check
fn main() {
    assert_eq!(put_in_bag(String::from("草地商店的柳木短劍")), "草地商店的柳木短劍");
    assert_eq!(outfit(String::from("草地商店的柳木短劍")), "草地商店的柳木短劍（已穿戴）");
    assert_eq!(outfit(String::from("草葉披風")), "草葉披風（已穿戴）");
}
```

```solution
fn put_in_bag(name: String) -> String {
    name
}

fn equip(mut name: String) -> String {
    name.push_str("（已穿戴）");
    name
}

fn outfit(shop: String) -> String {
    let bag = put_in_bag(shop);
    equip(bag)
}
```
