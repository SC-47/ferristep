## 整數除法留下多少？

瑪卡巴卡撿了 5 顆莓果，要平均放進 2 個袋子。先猜每袋能放幾顆完整的莓果，再按 **Ctrl+R**。

```rust
fn main() {
    let berries: i32 = 5;
    println!("每袋 {} 顆", berries / 2);
}
```

> ⚠️ 直覺陷阱
>
> 手算時，5 除以 2 可以寫成 2.5。Rust 用 `/` 除兩個整數時，結果也要是整數。小數部分會捨去，所以這裡每袋放 2 顆。

---

## 餘下多少？

每袋放 2 顆，兩袋用了 4 顆，還剩 1 顆。**餘數**就是整數除法分完後剩下的量。Rust 用 `%` 算餘數。

```rust
fn main() {
    let berries = 5;
    println!("剩下 {} 顆", berries % 2);
}
```

`println!` 的文字中如果有一個空的 `{}`，就把逗號後面算出的值放進去。要是只有 4 顆莓果，這行會顯示剩下幾顆？

---

## 比較兩個值

**條件**是一個可以回答真或假的問題。這裡比較經驗和門檻，也就是升級需要的 12 點經驗。`>` 問「有超過嗎？」。`>=` 問「有達到或超過嗎？」。`==` 問「剛好相等嗎？」。

```rust
fn main() {
    let xp: i64 = 12;
    println!("超過 12？{}", xp > 12);
    println!("達到 12？{}", xp >= 12);
    println!("剛好是 12？{}", xp == 12);
}
```

> ⚠️ 直覺陷阱
>
> 平常說「過關」，可能把剛好及格也算進去。用 `>` 比較時，剛好等於門檻會得到 `false`。升級規則要讓 12 點也過關，就用 `>=`。

---

## 依條件選一個結果

平常瑪卡巴卡有 12 點血。對方攻擊是 5，瑪卡巴卡的防禦是 2，所以實際傷害是 3。算出扣完的血量後，要讓結果最低為零。

```rust
fn main() {
    let hp = 12;
    let damage = 5 - 2;
    let remaining = hp - damage;
    let next_hp = if remaining < 0 {
        0
    } else {
        remaining
    };
    println!("剩餘血量 {next_hp}");
}
```

`<` 問「有比右邊小嗎？」。`<=` 問「有比右邊小或剛好相等嗎？」。`if` 後的條件為真就選第一段，否則選 `else` 後的那段。用大括號圈起來的一段程式叫**區塊**。選中的區塊以最後一行交出值，這一行末尾留空，也就是省略分號，整個 `if` 就會把選到的值交給 `next_hp`。

猜猜把 `hp` 改成 2 時會顯示多少。

---

## 自己試試

把 `todo!()` 換成扣血規則。先算目前血量扣掉傷害後的數字，再用 `if` 選出結果，最低是 0。兩個名字 `hp` 和 `damage` 分別代表這次的血量和實際傷害。檢查會用三組數字，涵蓋一般受傷、剛好扣完和傷害比血量還多的情況。

```exercise
fn remaining_hp(hp: i32, damage: i32) -> i32 {
    todo!()
}
```

```check
fn main() {
    assert_eq!(remaining_hp(12, 3), 9);
    assert_eq!(remaining_hp(3, 3), 0);
    assert_eq!(remaining_hp(2, 3), 0);
}
```

```solution
fn remaining_hp(hp: i32, damage: i32) -> i32 {
    let remaining = hp - damage;
    if remaining < 0 {
        0
    } else {
        remaining
    }
}
```
