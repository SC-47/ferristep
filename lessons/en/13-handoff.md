## Buy it, inspect it, equip it

Capybara buys an Orange Dart with the same 2-coin discount from lesson 08. Draw a box for the gear name. For every call, write down who can read it and draw an arrow from its owner.

```rust
fn buy(name: String) -> String {
    name
}

fn view_price(name: &str, price: i32) -> i32 {
    println!("Inspecting {name}");
    price - 2
}

fn wear(name: String) -> String {
    println!("Equipping {name}");
    name
}

fn main() {
    let shop = String::from("Meadow Shop's Orange Dart");
    let bag = buy(shop);
    let first = view_price(&bag, 8);
    let second = view_price(&bag, 8);
    let worn = wear(bag);
    println!("The two price checks: {first} and {second} coins");
    println!("Capybara has equipped {worn}");
}
```

| Step | Owner on the stack | Name on the heap |
| --- | --- | --- |
| Buy | `shop` → `buy`'s `name` → `bag` | Same string |
| Inspect twice | Still `bag`. Each call borrows an `&str`. | Same string |
| Equip | `bag` → `wear`'s `name` → `worn` | Same string |
| End of `main` | `worn` is responsible for cleanup | Memory is freed |

In lesson 06, a call began when its parameters got their values and ended when it returned. Here, the parameter type tells you whether the name changes hands or is borrowed just for the inspection.

---

## Borrow to inspect, hand it over to equip

Below, the inspection parameter is a `String`. Press **Ctrl+R** and follow the line numbers to find the call that takes the gear and the call that still needs it.

```should_fail
fn view_price(name: String) {
    println!("{name} costs 6 coins");
}

fn main() {
    let bag = String::from("Meadow Shop's Orange Dart");
    view_price(bag);
    let worn = bag;
    println!("Equipping {worn}");
}
```

> ⚠️ Intuition trap
>
> When you see a move error, adding `.clone()` can seem like an easy fix. It makes a separate copy of the name. If you treat that copy as another item, you've counted one too many. Inspection only needs to read, so use `name: &str` and `view_price(&bag)`. The original stays in the bag until you hand it off to equip it.

---

## What you can take with you

Data has a lifetime. If you make a copy, you can change either copy on its own. If different parts of a program use the same data, you need to know who can read it, who can change it, and when it's safe to free.

These questions come up in other languages too. Rust uses ownership and borrowing to check some of them during compilation, such as using an old name after a move or trying to change data while someone is still reading it. Borrowed text from lesson 11 and slices from lesson 12 let a function see just the part it needs.

---

## Project — The journey of one piece of gear

Complete the steps for buying, inspecting, equipping, and returning the gear in one program. Assume Capybara has enough coins and `price` already includes the discount. Returning the gear puts it back in the shop without a refund.

- In `buy`, use the mutable borrow of `coins` to subtract `price`, then return the name to the backpack.
- Have `view_price` display the borrowed name and return `price`.
- Have `wear_and_return` take ownership so Capybara can equip it. Display the name, then return the original value.

Finally, add the three calls in `journey`. Draw the path from `shop` to `bag`, then through Capybara to `returned_to_shop`. Which step only borrows the name? Once it's returned, when is it freed? Press **Ctrl+R** to check the name, the price paid, and the returned item.

```exercise
fn buy(name: String, price: i32, coins: &mut i32) -> String {
    todo!()
}

fn view_price(name: &str, price: i32) -> i32 {
    todo!()
}

fn wear_and_return(name: String) -> String {
    todo!()
}

fn journey(shop: String, price: i32, coins: &mut i32) -> String {
    let bag: String = todo!();
    let shown: i32 = todo!();
    assert_eq!(shown, price);
    let returned_to_shop: String = todo!();
    returned_to_shop
}
```

```check
fn main() {
    let mut coins = 12;
    let shop = String::from("Meadow Shop's Orange Dart");
    let returned_to_shop = journey(shop, 6, &mut coins);
    assert_eq!(coins, 6);
    assert_eq!(returned_to_shop, "Meadow Shop's Orange Dart");
    assert_eq!(view_price(&returned_to_shop, 6), 6);

    let returned_to_shop = journey(String::from("Hot-Spring Towel Cape"), 4, &mut coins);
    assert_eq!(coins, 2);
    assert_eq!(returned_to_shop, "Hot-Spring Towel Cape");
    assert_eq!(view_price(&returned_to_shop, 4), 4);
}
```

```solution
fn buy(name: String, price: i32, coins: &mut i32) -> String {
    *coins = *coins - price;
    name
}

fn view_price(name: &str, price: i32) -> i32 {
    println!("Inspecting {name}");
    price
}

fn wear_and_return(name: String) -> String {
    let worn = name;
    println!("Capybara equips {worn}");
    worn
}

fn journey(shop: String, price: i32, coins: &mut i32) -> String {
    let bag = buy(shop, price, coins);
    let shown = view_price(&bag, price);
    assert_eq!(shown, price);
    let returned_to_shop = wear_and_return(bag);
    returned_to_shop
}
```

---

## Try it yourself

In `outfit`, hand the shop's name to `buy` and receive it in `bag`. Borrow the same `bag` for two price checks and record the results through the mutable borrows `first` and `second`. Finally, hand the name to `wear`, which adds 1 to the equip count and returns the name. Use the last line of `outfit` to give the name to Capybara.

```exercise
fn buy(name: String) -> String {
    name
}

fn view_price(name: &str, price: i32) -> i32 {
    println!("Inspecting {name}");
    price - 2
}

fn wear(name: String, times: &mut i32) -> String {
    *times = *times + 1;
    name
}

fn outfit(shop: String, price: i32, first: &mut i32, second: &mut i32, times: &mut i32) -> String {
    todo!()
}
```

```check
fn check_outfit(name: &str, price: i32, expected: i32) {
    let mut first = 0;
    let mut second = 0;
    let mut times = 0;
    let worn = outfit(String::from(name), price, &mut first, &mut second, &mut times);
    assert_eq!(worn, name);
    assert_eq!(first, expected);
    assert_eq!(second, expected);
    assert_eq!(times, 1);
}

fn main() {
    check_outfit("Meadow Shop's Orange Dart", 8, 6);
    check_outfit("Hot-Spring Towel Cape", 5, 3);
}
```

```solution
fn buy(name: String) -> String {
    name
}

fn view_price(name: &str, price: i32) -> i32 {
    println!("Inspecting {name}");
    price - 2
}

fn wear(name: String, times: &mut i32) -> String {
    *times = *times + 1;
    name
}

fn outfit(shop: String, price: i32, first: &mut i32, second: &mut i32, times: &mut i32) -> String {
    let bag = buy(shop);
    *first = view_price(&bag, price);
    *second = view_price(&bag, price);
    wear(bag, times)
}
```
