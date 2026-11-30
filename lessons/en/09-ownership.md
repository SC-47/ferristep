## Follow one Orange Dart

Capybara wants to put the shop's Orange Dart in the backpack and then equip it. For now, a single `String` represents the gear. **Ownership** determines who can hand off the data and who is responsible for freeing it. The name that holds it is its current **owner**.

```rust
fn equip(gear: String) -> String {
    println!("Equipping {gear}");
    gear
}

fn main() {
    let shop = String::from("Meadow Shop's Orange Dart");
    let bag = shop;
    let worn = equip(bag);
    println!("Capybara has equipped {worn}");
}
```

Handing ownership to another name is a **move**. On paper, draw a box for the text on the heap and an arrow from its current owner to that box.

| Step | Owner on the stack | What happens to the old owner? |
| --- | --- | --- |
| The shop gets the gear ready | `shop` | |
| ① `let bag = shop` | `bag` | `shop` is no longer usable |
| ② Call `equip(bag)` | `gear` | `bag` is no longer usable |
| ③ Return the value to `worn` | `worn` | The `equip` stack layer goes away |
| `main` ends | `worn` goes out of scope | The text on the heap is freed |

> ⚠️ Intuition trap
>
> An extra name can make it look like there's an extra dart. Follow all three handoffs: the same text stays on the heap the whole time. In the end, `worn` is responsible for freeing it.

---

## Can you still use the old name?

Press **Ctrl+R**. Find the line in the diagnostic that gives the gear away and the one that tries to use it from its original place.

```should_fail
fn main() {
    let shop = String::from("Meadow Shop's Orange Dart");
    let bag = shop;
    println!("The bag contains {bag}");
    println!("The shop still has {shop}");
}
```

> ⚠️ Intuition trap
>
> The shop had the dart a moment ago, so it feels natural to look it up there. Line 3 already moved it to `bag`. When line 5 tries to use `shop`, the compiler reports `E0382`. To display the gear, use its current owner, `bag`.

---

## Small numbers can be copied

Think back to assignment in lesson 02. The equals sign takes a value from the right and gives it to the left. For an `i32`, Rust copies the number. Each name can keep using its own value.

```rust
fn main() {
    let price: i32 = 8;
    let receipt_price = price;
    println!("List price: {price}, receipt price: {receipt_price}");
}
```

Try declaring `price` with `let mut` and adding `price = 6;` after the copy. Guess what the receipt will say, then press **Ctrl+R**.

---

## Make a copy when you need two strings

Use `shop.clone()` to explicitly ask for a **copy** of the text in `shop`. The dot and parentheses let you call a named operation on that value. Here, `clone()` allocates separate space, so each name owns its own text.

```rust
fn main() {
    let shop = String::from("Meadow Shop's Orange Dart");
    let sign = shop.clone();
    println!("Original name: {shop}");
    println!("Name on display: {sign}");
}
```

A display sign can have its own copy of the text. When you're handing off the gear like on the first page, just move the original.

---

## Try it yourself

Complete the two functions that take ownership. Have `put_in_bag` return the gear name as it received it. In `equip`, add “ (equipped)” once to the end of the name and return it. `name.push_str(" (equipped)")` appends the text to `name`, so its parameter already uses `mut`.

Finally, call both functions in order in `outfit`. The second takes the value returned by the first. Press **Ctrl+R** to check the original name and the suffix with different gear.

```exercise
fn put_in_bag(name: String) -> String {
    todo!()
}

fn equip(mut name: String) -> String {
    todo!()
}

fn outfit(shop: String) -> String {
    todo!()
}
```

```check
fn main() {
    assert_eq!(put_in_bag(String::from("Meadow Shop's Orange Dart")), "Meadow Shop's Orange Dart");
    assert_eq!(outfit(String::from("Meadow Shop's Orange Dart")), "Meadow Shop's Orange Dart (equipped)");
    assert_eq!(outfit(String::from("Hot-Spring Towel Cape")), "Hot-Spring Towel Cape (equipped)");
}
```

```solution
fn put_in_bag(name: String) -> String {
    name
}

fn equip(mut name: String) -> String {
    name.push_str(" (equipped)");
    name
}

fn outfit(shop: String) -> String {
    let bag = put_in_bag(shop);
    equip(bag)
}
```
