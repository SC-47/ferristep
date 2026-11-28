## 函式暫用的地方

卡比巴拉走進商店。商店標價 8 枚金幣，今天少收 2 枚。電腦把程式正在用的值放在**記憶體**裡。先畫出商店算價格時用到的地方。

```rust
fn checkout(price: i32) -> i32 {
    let discount = 2;
    price - discount
}

fn main() {
    let total = checkout(8);
    println!("結算 {total} 枚金幣");
}
```

**堆疊**是函式執行時暫用的記憶體。每次呼叫會加上一層，給這次呼叫的參數和暫用值。用這張簡圖追蹤第 06 課的呼叫。

| 時刻 | 堆疊下層 `main` | 堆疊上層 `checkout` |
| --- | --- | --- |
| 正在算價格 | 等結算數字 | `price` 是 8，`discount` 是 2 |
| 結算交回後 | `total` 是 6 | 這層已收回 |

---

## 另找一塊地方放長名稱

**配置**是向電腦要一塊可用的記憶體。**堆積**是可以另外配置空間的地方。一串文字叫**字串**，`String` 是能保存文字的型別。用 `String::from("…")` 建立一個 `String`，會在堆積配置空間，把雙引號裡的文字存進去。

```rust
fn main() {
    let name = String::from("草地商店的柳木短劍");
    println!("{name}");
}
```

| 堆疊上 `main` 的暫用空間 | 堆積上另外配置的空間 |
| --- | --- |
| `name` 記著文字放在哪裡、用了多大空間等資訊 | 草地商店的柳木短劍 |

> ⚠️ 直覺陷阱
>
> 看到 `name` 就能顯示整串字，容易以為那一格裝著全部文字。這個名字旁的小份資料記著位置。真正的文字在圖的右邊。

---

## 走出大括號時收回

**使用範圍**是程式裡可以用某個名字的地方。這段內層區塊裡的 `name` 只能從取名之後用到內層的右大括號。外層的 `price` 在內層開始之前就已經取好名字，內層結束後仍然可以用。

```rust
fn main() {
    let price = 8;
    {
        let name = String::from("草地商店的柳木短劍");
        println!("{name}");
    }
    println!("標價 {price} 枚金幣");
}
```

走到內層結尾時，Rust 會收回這個 `String` 在堆積用的空間。各種程式可以用不同做法管理記憶體，有的要寫程式的人手動歸還，有的在執行中自動找出已用不到的資料再收回。這個 Rust 範例依區塊的範圍決定收回的時機。

> ⚠️ 直覺陷阱
>
> 卡比巴拉還看得到商店畫面時，算價格的函式早就可能做完了。資料何時收回要看程式走到哪個區塊的結尾。畫面有沒有換頁是另一件事。

---

## 自己試試

折扣只在內層區塊用，先把它移到內層。用外層給的 `price` 扣掉折扣，讓大括號把算好的數字交給 `total`。外層最後直接交回 `total`。按 **Ctrl+R** 核對原價 8 枚時收 6 枚，也會試另一個價格。

```exercise
fn checkout(price: i32) -> i32 {
    let total = {
        todo!()
    };
    let discount = 2;
    todo!()
}
```

```check
fn main() {
    assert_eq!(checkout(8), 6);
    assert_eq!(checkout(12), 10);
}
```

```solution
fn checkout(price: i32) -> i32 {
    let total = {
        let discount = 2;
        price - discount
    };
    total
}
```
