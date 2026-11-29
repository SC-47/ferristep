## 寫一條挑選規則

卡比巴拉要過窄木橋，先列出單件重量不超過 2 的裝備。第 05 課用 `for` 逐項走訪。**迭代器**也能一次交出一項，還可以先接好挑選、轉換等步驟。`gear.iter()` 從清單建立一個逐項借看的迭代器。

**閉包**像一小段可以交給別人呼叫的函式。`|item| item.weight <= limit` 用兩條直線框住參數 `item`，後面寫每次呼叫要算的結果。這個閉包還借用了外面已有的 `limit`。

`filter` 接一個回傳 `bool` 的閉包，留下結果是 `true` 的項目。`collect` 讓迭代器開始走訪，收齊結果。這裡把結果交給 `Vec<_>`，底線請 Rust 推出項目型別。留下的是借來看的裝備。`sort_by_key` 用閉包替每件裝備取出排序用的數值，這裡取重量。

```rust
struct Gear {
    name: String,
    weight: i32,
}

fn main() {
    let gear = vec![
        Gear { name: String::from("溫泉毛巾披風"), weight: 3 },
        Gear { name: String::from("橘之鏢"), weight: 2 },
        Gear { name: String::from("浮湯草環"), weight: 1 },
    ];
    let limit = 2;
    let mut light: Vec<_> = gear.iter()
        .filter(|item| item.weight <= limit)
        .collect();

    light.sort_by_key(|item| item.weight);
    for item in &light {
        println!("{} 重 {}", item.name, item.weight);
    }
    println!("原清單仍有 {} 件", gear.len());
}
```

先猜篩選後有哪兩件，再猜排序後誰在前面。

> ⚠️ 直覺陷阱
>
> 螢幕只印出兩件，容易以為最重的披風被丟掉了。`iter()` 只借看原清單，`filter` 決定哪些項目會交給 `collect`。排序改的是新清單裡借用的排列，原清單的內容和順序都還在。

---

## 只取防禦，再加起來

卡比巴拉改好目前穿戴的配置，要算這幾件的防禦總和。`map` 用閉包把每個借來的裝備換成一個結果，這裡取出可複製的防禦數字。`sum` 逐項把這些數字加起來，像第 05 課的累計。這裡用 `: i32` 指定要交回整數總和。

```rust
struct Gear {
    defense: i32,
}

fn main() {
    let equipped = vec![Gear { defense: 3 }, Gear { defense: 2 }];
    let total: i32 = equipped.iter().map(|item| item.defense).sum();
    println!("合計防禦 {total}");
}
```

`filter` 和 `map` 先接好步驟，等 `sum`、`collect` 或迴圈來取值時才逐項做。第 06 課用最後一個算式回傳，閉包也能用直線後的算式把結果交回。

---

## 把兩欄依位置配對

測試時左欄寫裝備名稱，右欄寫實測重量。`zip` 同時走訪兩欄，依位置把兩個值配成一組。`(name, weight)` 是這組值的兩個位置。這種用括號把數個值放在一起的型別叫**元組**，可以用樣式把各個位置拆出來。

`enumerate` 再給每組加上從 0 起算的索引，所以迴圈可用 `(index, (name, weight))` 依序取出行號和那一對。`into_iter()` 會接收整個清單並把項目交出去，這點和前面的 `iter()` 借看不同。

```rust
fn main() {
    let names = vec!["橘之鏢", "溫泉毛巾披風", "浮湯草環"];
    let weights = vec![2, 3];
    let pairs = names.into_iter().zip(weights.into_iter());

    for (index, (name, weight)) in pairs.enumerate() {
        println!("第 {} 行：{name} 重 {weight}", index + 1);
    }
}
```

> ⚠️ 直覺陷阱
>
> 浮湯草環在左欄有名字，右欄卻沒有重量。`zip` 等到任一欄用完就停止，所以只印兩行。若遊戲要求每件都有紀錄，可以先用 `len()` 確認兩欄筆數相同。

---

## 自己試試

兩個函式都用切片 `&[Gear]` 借看原清單。完成 `light_names`，先留下重量小於或等於上限的裝備，用 `map` 取出各件的 `item.name.clone()`，再收成一份可自行保管的名稱清單。保持原來的順序。

`light_defense` 用同樣的條件挑選，取出防禦再加總。按 **Ctrl+R** 核對剛好達上限、全數超重，以及原清單仍保有全部裝備。

```exercise
struct Gear {
    name: String,
    weight: i32,
    defense: i32,
}

fn light_names(gear: &[Gear], limit: i32) -> Vec<String> {
    todo!()
}

fn light_defense(gear: &[Gear], limit: i32) -> i32 {
    todo!()
}
```

```check
fn main() {
    let gear = vec![
        Gear { name: String::from("橘之鏢"), weight: 2, defense: 1 },
        Gear { name: String::from("溫泉毛巾披風"), weight: 3, defense: 4 },
        Gear { name: String::from("浮湯草環"), weight: 1, defense: 2 },
    ];
    assert_eq!(light_names(&gear, 2), vec!["橘之鏢", "浮湯草環"]);
    assert_eq!(light_defense(&gear, 2), 3);
    assert_eq!(light_names(&gear, 0).len(), 0);
    assert_eq!(light_defense(&gear, 0), 0);
    assert_eq!(gear.len(), 3);
    assert_eq!(gear[1].name, "溫泉毛巾披風");
    assert_eq!(gear[1].defense, 4);
}
```

```solution
struct Gear {
    name: String,
    weight: i32,
    defense: i32,
}

fn light_names(gear: &[Gear], limit: i32) -> Vec<String> {
    gear.iter()
        .filter(|item| item.weight <= limit)
        .map(|item| item.name.clone())
        .collect()
}

fn light_defense(gear: &[Gear], limit: i32) -> i32 {
    gear.iter()
        .filter(|item| item.weight <= limit)
        .map(|item| item.defense)
        .sum()
}
```
