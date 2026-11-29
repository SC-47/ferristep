## 讓背包隨時增減

第 12 課的陣列在建立時就決定了項目數量。卡比巴拉的背包會裝進橘之鏢和溫泉毛巾披風，也會拿出東西。**集合**是存放多筆資料的型別。用 `Vec` 做一份可增減、按位置排列的清單。`Vec<String>` 的角括號表示每個項目都是 `String`。

`Vec::new()` 建立空清單。用 `push` 把值交給清單，放到尾端。`remove` 用索引拿走一項，把值交回給呼叫者。這個方法需要有效索引，超過範圍會讓程式中止。

```rust
fn main() {
    let mut bag: Vec<String> = Vec::new();
    bag.push(String::from("橘之鏢"));
    bag.push(String::from("溫泉毛巾披風"));

    let worn = bag.remove(1);
    println!("穿戴 {worn}");
    println!("背包剩 {} 件", bag.len());
}
```

回想第 09 課的搬移。披風先由背包保管，拿出後交給 `worn`。把 `remove(1)` 改成 `remove(0)`，看看這次穿上哪件。

---

## 借看摸得到的那一格

用 `bag.get(index)` 借看一格，交回 `Option`。如果有這一格，`Some` 裡是借來的值，物品仍留在清單裡。索引越界時得到 `None`，可以決定要顯示什麼。

```rust
fn main() {
    let mut bag = vec!["橘之鏢", "溫泉毛巾披風", "浮湯草環"];
    let taken = bag.remove(1);
    println!("拿走 {taken}");
    match bag.get(1) {
        Some(name) => println!("索引 1 現在是 {name}"),
        None => println!("索引 1 沒東西"),
    }
    println!("背包仍有 {} 件", bag.len());
}
```

`vec![...]` 像陣列一樣列出起始項目，建立的是可增減的 `Vec`。這個短例子直接用引號內的 `&str` 當項目，所以 `get` 取到的是對那格的借用，也就是 `&&str`。用 `println!` 可以直接顯示借來的文字。

> ⚠️ 直覺陷阱
>
> 拿走披風，好像會在索引 1 留下一個洞。`remove` 會讓後面的項目往前移，所以原在索引 2 的浮湯草環移到索引 1。把 `get(1)` 改成 `get(2)` 再確認。

---

## 把重量從輕排到重

卡比巴拉想比較裝備的重量。先用另一份清單保存重量，這樣整理數字時，背包的物品順序仍照原本的排列。`sort()` 會直接把數字清單從小排到大，也就是**升冪**。

```rust
fn main() {
    let mut weights = vec![3, 1, 2];
    weights.sort();
    for weight in &weights {
        println!("{weight}");
    }
    println!("共 {} 筆", weights.len());
}
```

第 05 課用 `for` 逐項走訪。這裡用 `&weights` 讓每一輪只借看一項，所以跑完迴圈後仍能查看整份清單。排序後，非空清單的最輕項在索引 0，最重項在索引 `len() - 1`。要查最重項，先確認筆數大於 0。

---

## 自己試試

完成 `update_weights`。先加入 `added`，再移除 `remove_at` 那一格，最後用升冪排序。若移除位置越界，就跳過移除。兩個位置都以操作當時的清單為準。

`weight_at` 只讀數字，像第 12 課一樣用切片 `&[i32]` 接住借來的值，再用 `get` 借看指定位置。有數字時用第 10 課的 `*` 讀出並複製它，包在 `Some` 交回。查不到時交回 `None`。按 **Ctrl+R** 核對排序、空清單及越界查詢。

```exercise
fn update_weights(weights: &mut Vec<i32>, added: i32, remove_at: usize) {
    todo!()
}

fn weight_at(weights: &[i32], index: usize) -> Option<i32> {
    todo!()
}
```

```check
fn main() {
    let mut weights = vec![5, 2, 3];
    update_weights(&mut weights, 1, 1);
    assert_eq!(weights, vec![1, 3, 5]);
    assert_eq!(weight_at(&weights, 1), Some(3));
    assert_eq!(weight_at(&weights, 3), None);

    update_weights(&mut weights, 2, 10);
    assert_eq!(weights, vec![1, 2, 3, 5]);

    let mut empty = Vec::new();
    assert_eq!(weight_at(&empty, 0), None);
    update_weights(&mut empty, 7, 0);
    assert_eq!(empty.len(), 0);
}
```

```solution
fn update_weights(weights: &mut Vec<i32>, added: i32, remove_at: usize) {
    weights.push(added);
    if remove_at < weights.len() {
        weights.remove(remove_at);
    }
    weights.sort();
}

fn weight_at(weights: &[i32], index: usize) -> Option<i32> {
    match weights.get(index) {
        Some(weight) => Some(*weight),
        None => None,
    }
}
```
