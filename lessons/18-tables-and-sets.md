## 用名字查一筆資料

草地上撿到的湯邊草可以按名字記數量。每種材料的名字當**鍵**，也就是查詢用的名字。記在那個名字底下的數量叫**值**。Rust 用 `HashMap` 存一張從鍵到值的表，角括號依序寫鍵、值的型別。

`insert` 放入一個鍵和值。用 `get` 查一個鍵，找得到就借看它的值，找不到就收到 `None`。這張表用 `String` 保管名字，查詢時可以直接給它借來的文字 `&str`。第 16 課見過的 `use` 在這裡讓程式可以用短名字 `HashMap`。

```rust
use std::collections::HashMap;

fn main() {
    let mut materials: HashMap<String, i32> = HashMap::new();
    materials.insert(String::from("湯邊草"), 2);
    materials.insert(String::from("湯邊草"), 1);
    match materials.get("湯邊草") {
        Some(count) => println!("現有 {count} 把"),
        None => println!("還沒記錄"),
    }
}
```

> ⚠️ 直覺陷阱
>
> 先放 2 把，再放 1 把，看起來像兩次拾取。`insert` 第二次寫入同一個鍵時，只會把原值改成 1。這個鍵底下始終只有一筆。要累計，得先找到目前的數量。

---

## 找到那一格再加一

用 `entry(鍵)` 找到一個鍵的位置，再接 `.or_insert(0)`。若還沒有那個鍵，就先存入 0。接下來拿到的 `count` 是第 10 課的修改借用，不論這一格是原有的還是剛建立的。用 `*` 把數量加一。

```rust
use std::collections::HashMap;

fn pick_up(materials: &mut HashMap<String, i32>, name: &str) {
    let count = materials.entry(String::from(name)).or_insert(0);
    *count = *count + 1;
}

fn main() {
    let mut materials = HashMap::new();
    pick_up(&mut materials, "湯邊草");
    pick_up(&mut materials, "湯邊草");
    match materials.get("湯邊草") {
        Some(count) => println!("撿到 {count} 把"),
        None => println!("還沒記錄"),
    }
}
```

把第二次拾取改成「頭頂橘」，猜猜湯邊草的數量。兩個名字各有一格。

---

## 只記學過哪些技能

遊戲用固定、不重複的名字識別技能。可以用一張 `HashMap` 按技能名字查資料，例如「慢拍踏」貼地推進幾格。要記玩家選了哪些技能，用 `HashSet` 保存一組不重複的值。`insert` 放入一項，`contains` 回答有沒有這項。

```rust
use std::collections::HashMap;
use std::collections::HashSet;

fn main() {
    let mut steps: HashMap<String, i32> = HashMap::new();
    steps.insert(String::from("慢拍踏"), 2);
    steps.insert(String::from("浮湯跳"), 3);

    let mut learned: HashSet<String> = HashSet::new();
    learned.insert(String::from("慢拍踏"));
    learned.insert(String::from("慢拍踏"));
    println!("學過浮湯跳？{}", learned.contains("浮湯跳"));
    println!("共學了 {} 招", learned.len());
    match steps.get("慢拍踏") {
        Some(distance) => println!("慢拍踏往前 {distance} 格"),
        None => println!("找不到這招的資料"),
    }
}
```

> ⚠️ 直覺陷阱
>
> 呼叫兩次 `insert`，容易以為學了兩招。第二次給的是已經有的值，`HashSet` 仍然只保留一份。玩家也可以選浮湯跳，同一組裡的兩個不同名字才會算兩招。

---

## 自己試試

`pick_up` 收到一次拾取，找到該材料的數量並加 1。`learn` 收到玩家選擇的一招，把名字記入已學集合。用第 08 課的 `String::from(name)` 建立可交給表或集合保管的名字。按 **Ctrl+R** 核對同種材料累計、不同材料分開記，以及重複學同招只留下原來的一份。

```exercise
use std::collections::HashMap;
use std::collections::HashSet;

fn pick_up(materials: &mut HashMap<String, i32>, name: &str) {
    todo!()
}

fn learn(learned: &mut HashSet<String>, name: &str) {
    todo!()
}
```

```check
fn main() {
    let mut materials = HashMap::new();
    pick_up(&mut materials, "湯邊草");
    pick_up(&mut materials, "頭頂橘");
    pick_up(&mut materials, "湯邊草");
    assert_eq!(materials.get("湯邊草"), Some(&2));
    assert_eq!(materials.get("頭頂橘"), Some(&1));
    assert_eq!(materials.len(), 2);

    let mut learned = HashSet::new();
    learn(&mut learned, "慢拍踏");
    learn(&mut learned, "慢拍踏");
    assert_eq!(learned.len(), 1);
    assert_eq!(learned.contains("浮湯跳"), false);
    learn(&mut learned, "浮湯跳");
    assert_eq!(learned.len(), 2);
    assert_eq!(learned.contains("慢拍踏"), true);
    assert_eq!(learned.contains("浮湯跳"), true);
}
```

```solution
use std::collections::HashMap;
use std::collections::HashSet;

fn pick_up(materials: &mut HashMap<String, i32>, name: &str) {
    let count = materials.entry(String::from(name)).or_insert(0);
    *count = *count + 1;
}

fn learn(learned: &mut HashSet<String>, name: &str) {
    learned.insert(String::from(name));
}
```
