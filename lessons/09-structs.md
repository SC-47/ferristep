## 一張卡需要哪些欄位？

一張借書證同時有持有人和已借本數。可以分別選一個姓名與一個本數，每一種配對都能組成一張卡。這是**積型別**（product type）：每個值都包含所有欄位。若有兩個姓名和三種本數可選，就有二乘三種組合。Rust 用 `struct` 把這些欄位組成一個值，並用名稱標明各自的用途。

```rust
struct Card { holder: String, loans: u32 }

impl Card {
    fn holder(&self) -> &str { &self.holder }
    fn borrow_book(&mut self) { self.loans += 1; }
    fn close(self) -> String { self.holder }
}

fn main() {
    let mut card = Card { holder: "阿禾".into(), loans: 0 };
    card.borrow_book();
    println!("{}：{} 本", card.holder(), card.loans);
    println!("結清：{}", card.close());
}
```

畫出 `card` 裡的兩格：一格存著 `String` 字串值，記錄堆積上姓名文字的起點、長度與容量，另一格直接保存本數。把姓名字串放進 `holder`，就把清理緩衝區的責任交給卡。若整張卡移到另一個位置，兩格的值一起交接，文字緩衝區仍可留在原位。若只按值取出 `card.holder`，移出的是字串，`card.loans` 仍可讀。卡被銷毀時，仍由卡持有的欄位會一併清理。

---

## 從接收者讀出權限

`impl Card` 把操作寫在同一個型別下。把點號展開來看，`card.borrow_book()` 在這裡等同於 `Card::borrow_book(&mut card)`。三種接收者沿用前幾課的三種約定。

- `holder(&self)` 暫借整張卡來讀，回傳的切片仍指向原來的姓名文字。方法返回後，卡繼續保管那份文字。
- `borrow_book(&mut self)` 以可變參考獨占借用整張卡來改本數，所以範例以 `let mut` 建立綁定。借用結束後，呼叫端又能使用原卡。
- `close(self)` 接手整張卡，再從欄位移出姓名作為回傳值。呼叫者能接手該字串，原來的 `card` 已經移出。

> ⚠️ 直覺陷阱
>
> 寫慣 C# 的類別方法，你可能會以為呼叫 `close()` 只會改變原卡的狀態，之後還能再呼叫 `borrow_book()`。在 Rust 裡，`close(self)` 會接手整張卡，原綁定因此失去使用權。取出的姓名則交給接回它的人清理。

---

## 讓簽名只交出需要的權限

想把姓名切片留到加完本數後再印，先追兩份借用：`holder()` 透過 `&self` 借整張卡，切片還要用；`borrow_book()` 同時要求獨占整張卡。編譯器按簽名判斷兩者是否重疊。若直接用 `&card.holder` 借欄位，再用 `card.loans += 1` 改另一欄，兩個位置可以分開檢查。

關聯函式如 `Card::new` 沒有接收者，因為它要建立第一張卡。若初始本數應該永遠是零，可以讓關聯函式填入這個值，再用第 11 課的可見性規則限制誰能直接填寫欄位。

在紙上替卡加一項改名操作。若參數是 `String`，方法可以把新名字移進原欄位，舊字串在被覆寫時清理。若參數是 `&str`，方法只借到文字，要把它留在卡裡便可用 `to_owned()` 取得自己的字串。試著指出這兩條路上，新緩衝區是由誰準備的。
