## 用名字記住一個值

角色名字「瑪卡巴卡」是一個**值**，也就是程式可以使用的一筆資料。用 `let` 給值一個名字。這個可以用名字找到值的寫法叫**變數**。

```rust
fn main() {
    let name = "瑪卡巴卡";
    println!("{name}");
}
```

`let name = "瑪卡巴卡";` 把 `"瑪卡巴卡"` 交給 `name` 記住。顯示文字中的 `{name}` 會換成 `name` 目前記住的內容。猜猜把右邊的「瑪卡巴卡」改成「小栗」後會顯示什麼。

---

## 記住血量和鑰匙

**血量**是角色還能承受多少傷害的數字。瑪卡巴卡最多有 12 點血。一開始還沒拿到鑰匙。用 `false` 表示「沒有」，拿到時可以用 `true` 表示「有」。

```rust
fn main() {
    let max_hp = 12;
    let has_key = false;
    println!("血量上限 {max_hp}");
    println!("拿到鑰匙了嗎？{has_key}");
}
```

`max_hp` 是變數的名字，`12` 是它記住的值。預設用 `let` 取的名字只能在一開始給值，適合這裡固定的血量上限。

---

## 一行一行更新血量

瑪卡巴卡受到 3 點傷害，接著補回 2 點血。用 `let mut` 建立可以更新的變數。之後用 `=` 把右邊算好的值寫回左邊，這一步叫**指定**。

> ⚠️ 直覺陷阱
>
> 數學裡的等號表示兩邊相等。這裡的 `hp = hp - 3;` 要先用右邊的舊血量算出 9，再把左邊的血量改成 9。

```rust
fn main() {
    let mut hp = 12;
    hp = hp - 3;
    println!("{hp}");
    hp = hp + 2;
    println!("{hp}");
}
```

從 12 開始，在紙上記下兩次更新的血量。按 **Ctrl+R** 核對。

---

## 自己試試

把兩處 `todo!()` 換成算式。先扣 3 點血，再補回 2 點血。用每一步當時的血量來算，最後保留 `hp` 這一行。檢查會核對最後血量和原有上限。

```exercise
fn max_hp() -> i32 {
    12
}

fn after_hit_and_heal() -> i32 {
    let mut hp = max_hp();
    hp = todo!();
    hp = todo!();
    hp
}
```

```check
fn main() {
    assert_eq!(after_hit_and_heal(), 11);
    assert_eq!(max_hp(), 12);
}
```

```solution
fn max_hp() -> i32 {
    12
}

fn after_hit_and_heal() -> i32 {
    let mut hp = max_hp();
    hp = hp - 3;
    hp = hp + 2;
    hp
}
```
