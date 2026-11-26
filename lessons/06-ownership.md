## 移交站名後，誰能印它？

`String` 把文字存成堆積上的 UTF-8 位元組。字串值本身記著起點、長度和容量，也負責歸還那段空間。下面只有一份文字。讀到第二個 `let` 時，指出哪個名字還能用來印站名。

```rust
fn main() {
    let draft = String::from("七堵");
    let station = draft;
    println!("{station}");
}
```

> ⚠️ 直覺陷阱
>
> 寫慣 C# 的類別或 JavaScript 的物件，你可能會以為 `draft` 和 `station` 都能讀到「七堵」，但在 Rust 裡只剩 `station` 能讀，因為這次賦值把字串連同清理責任一起移給了它。

這稱為**移動**。堆積上的文字留在原位。若兩個名字都能獨立銷毀這份字串，先清理的一方會讓另一方的位址失效。移動之後，編譯器把來源視為已移出；到達 `main` 結尾，只須透過 `station` 清理一次。

---

## 逐行追蹤讀、寫與清理

要替站名補上「站」，可以讓函式接手字串，寫完再傳回。看見 `mut` 前，先把兩件事分開：誰擁有這個值？誰需要改動內容？

```rust
fn finish(mut name: String) -> String {
    name.push('站');
    name
}

fn main() {
    let draft = String::from("七堵");
    let station = finish(draft);
    println!("{station}");
}
```

| 時點 | 哪裡持有字串 | 能做什麼 |
| --- | --- | --- |
| 呼叫前 | main 的 draft | 讀、移出或銷毀 |
| 進入 finish | 參數 name | 讀、改寫、移出或銷毀 |
| 函式返回後 | main 的 station | 讀、移出或銷毀 |

呼叫時，參數按值接收 `String`，所以即使沒有第二個 `let`，所有權也會移動。`mut` 給新綁定寫入權，`push` 才能延長文字，必要時也能換一塊更大的緩衝區。末尾的 `name` 把更新後的字串移出函式，回到呼叫端。

試著遮住函式最後一行：如果函式改成不回傳字串，`name` 仍持有它直到函式結尾，那裡便是清理點。能否清理取決於是否仍擁有值；即使綁定沒有 `mut`，擁有者也可以把值交給 `drop`。

---

## 這一行需要的站名還在嗎？

```should_fail
fn main() {
    let draft = String::from("七堵");
    let mut station = draft;
    station.push('站');
    println!("修訂前：{draft}，修訂後：{station}");
}
```

診斷會指出移動發生在 `let mut station = draft;`，而最後一行還想讀 `draft`。就算 `push` 恰好沒有重新配置，結果也一樣：移動當下，來源就失去了這個字串。

若工作是「修訂前後各印一次」，可以在移交前就印 `draft`，最後只印 `station`。若工作是「保留兩個版本，稍後一併列印」，就讓第二行使用 `draft.clone()`。`String` 的複製會為這份非空文字配置獨立的緩衝區，因此修改新版站名後，舊版仍是「七堵」，兩個版本也能各自清理。

---

## 借來的站名有多長？

完成 `station_length`，回傳站名的 UTF-8 位元組數。參數是借來的 `&str`，所以呼叫後原本的站名還能繼續使用。例如「七堵」佔 6 個位元組。

```exercise
fn station_length(name: &str) -> usize {
    todo!()
}
```

```check
fn main() {
    let name = String::from("七堵");
    assert_eq!(station_length(&name), 6);
    assert_eq!(station_length("Rust"), 4);
    assert_eq!(station_length(""), 0);
}
```

```solution
fn station_length(name: &str) -> usize {
    name.len()
}
```
