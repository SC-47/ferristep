## Borrow something to read it

Capybara wants to show the shopkeeper the dart's name. In the previous lesson, passing a `String` directly to a function changed its owner. This time, pass `&worn` so the function can read the original value. This is a **shared borrow**, here used for reading. Write the parameter type as `&String` for a borrowed `String`.

```rust
fn inspect(name: &String) {
    println!("The shopkeeper sees {name}");
}

fn main() {
    let worn = String::from("Meadow Shop's Orange Dart");
    inspect(&worn);
    println!("Capybara has equipped {worn}");
}
```

> ⚠️ Intuition trap
>
> Showing the gear to the shopkeeper can feel like handing it over. The parameter `name` only borrows it to read. `worn` still owns the gear name both before and after the call.

---

## Borrow something to repair it

**Durability** measures how much use an item has left. The Orange Dart has 3 durability, and the shopkeeper can restore 2 points. Pass `&mut durability` to let the function update the original value. This is a **mutable borrow**, and the parameter type is `&mut i32`. Put `*` before the parameter name to read or update the value it refers to.

```rust
fn repair(points: &mut i32) {
    *points = *points + 2;
}

fn main() {
    let mut durability = 3;
    repair(&mut durability);
    println!("Durability after repair: {durability}");
}
```

Declare the original `durability` with `let mut` so it can change. After the function finishes, the last line reads the updated number using the original name.

---

## Can you change it while someone's reading?

Several shared borrows can read the same value at once. A mutable borrow needs exclusive access while it's in use. Press **Ctrl+R** to see where the two borrows overlap.

```should_fail
fn main() {
    let mut durability = 3;
    let view = &durability;
    let repair = &mut durability;
    *repair = *repair + 2;
    println!("Durability on inspection: {view}");
}
```

`E0502` points out that line 4 tries to borrow the value to change it, while line 6 still uses the shared borrow from line 3. Move line 6 before line 4 so the inspection finishes before the repair starts.

---

## Let each repair finish before starting the next

A borrow can end at its last use. The two mutable borrows below are both in `main`. By the time the second starts, the first has already been used for the last time.

```rust
fn main() {
    let mut durability = 3;
    let first = &mut durability;
    *first = *first + 2;
    let second = &mut durability;
    *second = *second + 2;
    println!("Durability after two repairs: {durability}");
}
```

---

## Try two mutable borrows at once

This time, the program still uses the first borrow to update durability after taking out the second borrow. Press **Ctrl+R**. Find the line where the second borrow starts, then find the last use of the first one.

```should_fail
fn main() {
    let mut durability = 3;
    let first = &mut durability;
    let second = &mut durability;
    *second = *second + 2;
    *first = *first + 2;
}
```

> ⚠️ Intuition trap
>
> If two shopkeepers make their updates on separate lines, it can look like their repairs happen one at a time. But when line 4 borrows the value for `second`, line 6 still needs `first`. `E0499` reports the overlap. On the previous page, `first` was finished before `second` borrowed the value.

---

## Try it yourself

Have `is_named` compare two borrowed gear names. As in lesson 06, the parameters receive values in order. This time, use `name == expected` to compare the text they refer to. Then have `repair` add 2 to the borrowed durability. Press **Ctrl+R** to check that you can still read the gear after inspecting it and that the repair updates durability.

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
    let worn = String::from("Meadow Shop's Orange Dart");
    let sword = String::from("Meadow Shop's Orange Dart");
    let cloak = String::from("Hot-Spring Towel Cape");
    assert_eq!(is_named(&worn, &sword), true);
    assert_eq!(is_named(&worn, &cloak), false);
    assert_eq!(worn, "Meadow Shop's Orange Dart");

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
