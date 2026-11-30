## 把型別留給呼叫時決定

第 51 課的武器和護符都能回報攻擊加成。現在要算武器清單的總和，也要算護符清單的總和。兩次都從 0 開始，逐件問加成，再把得到的整數相加。

可以用 **泛型** 寫一份步驟。第 06 課的參數讓呼叫者傳進不同的值。這次多一個**型別參數** `T`，讓每次呼叫帶入的清單決定元素型別。寫成 `fn total_bonus<T: AttackBonus>`，冒號後的 `AttackBonus` 限定 `T` 必須實作這個 trait。這叫作 **trait 限制**。因此函式可以對每個元素呼叫 `attack_bonus()`。

---

## 每個清單有一種元素型別

`&[T]` 借看一段元素，不取走清單。把 `Vec` 交給這種參數時，可直接寫 `&清單變數`。先找出下面兩次呼叫各自的 `T`，再按 **Ctrl+R** 看總和。

```rust
trait AttackBonus {
    fn attack_bonus(&self) -> i32;
}

struct Weapon {
    sharpness: i32,
}

impl AttackBonus for Weapon {
    fn attack_bonus(&self) -> i32 {
        self.sharpness
    }
}

struct Charm {
    woven_bonus: i32,
}

impl AttackBonus for Charm {
    fn attack_bonus(&self) -> i32 {
        self.woven_bonus
    }
}

fn total_bonus<T: AttackBonus>(items: &[T]) -> i32 {
    let mut total = 0;
    for item in items {
        total += item.attack_bonus();
    }
    total
}

fn main() {
    let darts = vec![Weapon { sharpness: 8 }, Weapon { sharpness: 3 }];
    let charms = vec![Charm { woven_bonus: 2 }];
    println!("武器 +{}", total_bonus(&darts));
    println!("護符 +{}", total_bonus(&charms));
}
```

> ⚠️ 直覺陷阱
>
> 一次呼叫只有一個 `T`。這裡第一個清單全是武器，第二個清單全是護符。可以相加的是方法回傳的整數，`T: AttackBonus` 本身只答應能問加成。

---

## 結構也可以把欄位型別留到建立時再決定

`struct Slot<T>` 讓一個格子的 `item` 欄位型別由放入的值決定。格子只負責存放資料，所以這裡寫 `<T>` 就夠了。`Slot<Weapon>` 與 `Slot<Look>` 是兩種型別，分別能放武器與外觀。看看哪個格子保管數字、哪個保管名稱，再執行。

```rust
struct Slot<T> {
    item: T,
}

struct Weapon {
    sharpness: i32,
}

struct Look {
    name: String,
}

fn main() {
    let weapon = Slot { item: Weapon { sharpness: 8 } };
    let look = Slot { item: Look { name: String::from("甘蔗劍") } };
    println!("加成 +{}，外觀 {}", weapon.item.sharpness, look.item.name);
}
```

---

## 自己試試

完成 `total_bonus`，借看一段能回報攻擊加成的裝備，算出加成總和。沒有裝備時，加成是 0。可以用上頁的逐件加法，也可以用第 19 課的整理方式。按 **Ctrl+R** 檢查。

```exercise
trait AttackBonus {
    fn attack_bonus(&self) -> i32;
}

fn total_bonus<T: AttackBonus>(items: &[T]) -> i32 {
    todo!()
}
```

```check
struct Dart(i32);
struct Knot(i32);

impl AttackBonus for Dart {
    fn attack_bonus(&self) -> i32 {
        self.0
    }
}

impl AttackBonus for Knot {
    fn attack_bonus(&self) -> i32 {
        self.0 * 2
    }
}

fn main() {
    assert_eq!(total_bonus(&[Dart(8), Dart(3)]), 11);
    assert_eq!(total_bonus(&[Knot(2), Knot(3)]), 10);
    let empty: Vec<Dart> = Vec::new();
    assert_eq!(total_bonus(&empty), 0);
}
```

```solution
trait AttackBonus {
    fn attack_bonus(&self) -> i32;
}

fn total_bonus<T: AttackBonus>(items: &[T]) -> i32 {
    let mut total = 0;
    for item in items {
        total += item.attack_bonus();
    }
    total
}
```

在自己的 Cargo 專案裡，用同一個函式算兩種裝備的加成，分別測試兩個清單各有兩件裝備，再測一個空清單。
