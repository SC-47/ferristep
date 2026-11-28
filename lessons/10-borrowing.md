## 借來看看

卡比巴拉想讓店員看看劍的名稱。上一課把 `String` 直接交給函式會換主人。這次用 `&worn` 給函式一個可以讀原值的方式，叫做**讀取借用**。參數的型別寫成 `&String`，意思是借來讀的 `String`。

```rust
fn inspect(name: &String) {
    println!("店員看到 {name}");
}

fn main() {
    let worn = String::from("草地商店的柳木短劍");
    inspect(&worn);
    println!("卡比巴拉穿著 {worn}");
}
```

> ⚠️ 直覺陷阱
>
> 裝備交給店員看了一眼，容易以為店員就成了主人。參數 `name` 只有讀取借用。呼叫前後，`worn` 都是裝備名稱的主人。

---

## 借來修理

**耐久**是裝備還能用多少的數字。短劍現在只有 3 點，店員可以補回 2 點。要讓函式改原來的值，用 `&mut durability` 做**修改借用**。接它的參數是 `&mut i32`。在參數名前加 `*`，可以讀或更新借來的那個值。

```rust
fn repair(points: &mut i32) {
    *points = *points + 2;
}

fn main() {
    let mut durability = 3;
    repair(&mut durability);
    println!("修理後耐久 {durability}");
}
```

原來的 `durability` 要能改，所以宣告時用 `let mut`。函式做完後，最後一行用原來的名字讀出更新過的數字。

---

## 讀到一半可以改嗎？

同一份資料可以同時借給幾個人讀。修改借用使用期間，需要獨自使用這份資料。按 **Ctrl+R** 看這兩次借用在哪裡重疊。

```should_fail
fn main() {
    let mut durability = 3;
    let view = &durability;
    let repair = &mut durability;
    *repair = *repair + 2;
    println!("查看的耐久 {view}");
}
```

`E0502` 指出第 4 行要借來改，第 6 行卻還要用第 3 行借到的讀取借用。把第 6 行移到第 4 行之前，讀完才開始修，兩次借用就能依序做。

---

## 兩次修理要排隊

最後一次使用也能決定借用何時結束。下方兩次修改借用都寫在 `main` 裡。第二次開始前，第一次已經用完了。

```rust
fn main() {
    let mut durability = 3;
    let first = &mut durability;
    *first = *first + 2;
    let second = &mut durability;
    *second = *second + 2;
    println!("兩次修理後耐久 {durability}");
}
```

---

## 同時握著兩份修改權

這次拿到第二次借用後，還會用第一次借用來改耐久。按 **Ctrl+R**，找出第二次借用開始的那一行，再找第一次借用在哪一行才用完。

```should_fail
fn main() {
    let mut durability = 3;
    let first = &mut durability;
    let second = &mut durability;
    *second = *second + 2;
    *first = *first + 2;
}
```

> ⚠️ 直覺陷阱
>
> 兩個店員只在不同的行更新，容易以為就是分開修。第 4 行要借給 `second` 時，第 6 行還要用 `first`，所以那份借用仍在使用期間。`E0499` 指出兩次修改借用重疊了。上一頁先把 `first` 用完才借給 `second`，兩次就能依序做。

---

## 自己試試

讓 `is_named` 比較兩份借來的裝備名稱是否相同。兩個參數就像第 06 課一樣照順序接到值，這次直接用 `name == expected` 比較它們讀到的文字。再讓 `repair` 把借來的耐久補回 2 點。按 **Ctrl+R** 核對查看後還能讀原裝備，以及更新後的耐久。

```exercise
fn is_named(name: &String, expected: &String) -> bool {
    todo!()
}

fn repair(points: &mut i32) {
    todo!();
}
```

```check
fn main() {
    let worn = String::from("草地商店的柳木短劍");
    let sword = String::from("草地商店的柳木短劍");
    let cloak = String::from("草葉披風");
    assert_eq!(is_named(&worn, &sword), true);
    assert_eq!(is_named(&worn, &cloak), false);
    assert_eq!(worn, "草地商店的柳木短劍");

    let mut durability = 3;
    repair(&mut durability);
    assert_eq!(durability, 5);
    repair(&mut durability);
    assert_eq!(durability, 7);
}
```

```solution
fn is_named(name: &String, expected: &String) -> bool {
    name == expected
}

fn repair(points: &mut i32) {
    *points = *points + 2;
}
```
