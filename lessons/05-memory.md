## 函式返回後，讀數留在哪裡？

每次呼叫函式，都需要存放參數和區域變數。可以在紙上為這次呼叫畫一格，稱為**呼叫框架**。呼叫一層就多一格，返回時收回最新的一格，這是堆疊的模型。實際編譯時，有些值可以放進暫存器，甚至整段計算都可以省掉。

```rust
fn record(mm: u32) -> Box<u32> {
    let reading = Box::new(mm);
    reading
}

fn main() {
    let saved = record(12);
    println!("{} 毫米", *saved);
}
```

`Box::new(mm)` 在堆積配置空間，存入整數 12，再交出一個持有該位址、負責歸還空間的 `Box<u32>`。在 `record` 返回前，先畫出兩個位置；返回後，再改畫左邊。

```text
返回前   record 裡的 reading ──擁有──▶ 堆積上的 12
返回後   main   裡的 saved   ──擁有──▶ 同一位置的 12
```

`reading` 的區域位置隨著呼叫結束而失效。它原先持有的 `Box` 已經作為結果移給呼叫端，因此堆積空間仍然有效。`*saved` 沿著盒內的位址找到整數。若只是要交出一個整數，函式也可以直接回傳 `u32`；這裡特意用盒子，才能分開觀察兩個位置。

`saved` 持有盒子，可以讀取盒內的整數，也負責在盒子銷毀時歸還那段空間。若還要用 `*saved = 0` 改寫整數，宣告時須用 `let mut saved`。清理責任隨盒子移交，寫入權則由接手的綁定決定。

---

## 在同一個位置，分別取出欄位和整個值

先定義一筆只有一個欄位的讀數。`Reading` 和它的 `mm` 都能放在區域變數裡。依序對兩者做按值賦值，原位置分別還能不能讀？

```rust
struct Reading { mm: u32 }

fn main() {
    let first = Reading { mm: 12 };
    let amount = first.mm;
    let last = first;
    println!("記下 {amount}，交出的讀數是 {}", last.mm);
}
```

`u32` 實作了 `Copy`，表示按值取用時允許隱式複製。取出欄位後，`amount` 保存自己的 12，`first.mm` 也仍可讀。接著取用整筆 `first` 時，編譯器看的是 `Reading` 本身。這個型別沒有宣告 `Copy`，所以值移給 `last`，後續必須從新位置讀它。

> ⚠️ 直覺陷阱
>
> 熟悉 C# 的 struct 與 class，你可能會以為宣告成 `struct`，賦值就會自動留下兩份讀數，但在 Rust 裡這個 `Reading` 會移動，因為隱式複製要由型別實作 `Copy`。即使它只含一個整數也適用這條規則。

回看上一頁：`Box<u32>` 也會移動。若盒子的位址可以直接複製成兩個獨立的擁有者，兩邊就會各自歸還同一塊空間。反過來，透過 `*saved` 取出的整數可以複製，即使這個整數存放在堆積。

---

## 哪一行會清理這一筆資料？

型別可以實作 `Drop`，指定值被銷毀時要做的事。讓它印一行字，觀察訊息出現在內層區塊結束時、呼叫 `drop` 時，還是 `main` 結束時。

```rust
struct Batch { count: Box<u32> }

impl Drop for Batch {
    fn drop(&mut self) {
        println!("結束記錄，共 {} 筆", *self.count);
    }
}

fn main() {
    let batch = {
        let current = Batch { count: Box::new(3) };
        current
    };
    println!("讀數已核對");
    drop(batch);
    println!("開始下一批");
}
```

內層區塊在查核前就結束了，但 `current` 已經移出，所以此時沒有清理訊息。`drop(batch)` 按值接手這批資料，銷毀時先執行自訂動作，這時還能讀到筆數 3。接著欄位也會被清理，盒子歸還堆積配置，最後才印出「開始下一批」。

若省略 `drop(batch)`，`batch` 會一直擁有這個值，到 `main` 的右大括號才清理。重新排一次三行輸出，可以驗證「最後一次讀資料」與「銷毀資料」分別發生在哪裡。
