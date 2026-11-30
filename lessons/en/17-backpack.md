## Let the backpack grow and shrink

The array in lesson 12 had a fixed number of items. Capybara can put an Orange Dart and a Hot-Spring Towel Cape in the backpack and take them out again. A **collection** is a type that holds multiple values. Use a `Vec` for a list that grows and shrinks and keeps items in order. In `Vec<String>`, each item is a `String`.

`Vec::new()` creates an empty list. Use `push` to hand a value to the list and put it at the end. `remove` takes an item out by its index and returns it to the caller. It needs a valid index. If the index is out of bounds, the program stops.

```rust
fn main() {
    let mut bag: Vec<String> = Vec::new();
    bag.push(String::from("Orange Dart"));
    bag.push(String::from("Hot-Spring Towel Cape"));

    let worn = bag.remove(1);
    println!("Equipping {worn}");
    println!("Items left in the backpack: {}", bag.len());
}
```

Think back to moves in lesson 09. The backpack owns the cape at first. Taking it out gives it to `worn`. Change `remove(1)` to `remove(0)` and see what Capybara equips this time.

---

## Borrow an item if it's there

Use `bag.get(index)` to borrow the item at a position. It returns an `Option`. If the position exists, `Some` holds a borrow and the item stays in the list. If it's out of bounds, you get `None` and can choose what to display.

```rust
fn main() {
    let mut bag = vec!["Orange Dart", "Hot-Spring Towel Cape", "Soakgrass Ring"];
    let taken = bag.remove(1);
    println!("Removed {taken}");
    match bag.get(1) {
        Some(name) => println!("Index 1 now holds {name}"),
        None => println!("There is nothing at index 1"),
    }
    println!("Items still in the backpack: {}", bag.len());
}
```

`vec![...]` lists the starting items like an array, but creates a growable `Vec`. This example puts quoted `&str` values in the list. Since `get` borrows the value at that position, it gives you an `&&str` when it finds one. You can print the borrowed text directly with `println!`.

> ⚠️ Intuition trap
>
> Taking out the cape might seem to leave a hole at index 1. `remove` shifts the later items forward, so the Soakgrass Ring moves from index 2 to index 1. Try changing `get(1)` to `get(2)` to check.

---

## Sort weights from lightest to heaviest

Capybara wants to compare gear weights. Store the weights in a separate list so you can sort the numbers while keeping the backpack items in their original order. `sort()` puts the numbers directly into **ascending order**, smallest to largest.

```rust
fn main() {
    let mut weights = vec![3, 1, 2];
    weights.sort();
    for weight in &weights {
        println!("{weight}");
    }
    println!("{} weights in total", weights.len());
}
```

In lesson 05, `for` went through values one at a time. Here, `&weights` lets each iteration borrow an item, so the whole list is still available when the loop ends. After sorting a nonempty list, the lightest item is at index 0 and the heaviest is at index `len() - 1`. Check that the list has at least one item before looking up the heaviest.

---

## Try it yourself

Complete `update_weights`. Append `added`, then remove the item at `remove_at`, then sort in ascending order. If the removal index is out of bounds, skip the removal. For each step, work with the list as it exists at that point.

`weight_at` only reads numbers. Accept a borrowed slice, `&[i32]`, as in lesson 12 and use `get` to borrow the requested position. If you find a number, use `*` from lesson 10 to read and copy it, then return it in `Some`. If the position doesn't exist, return `None`. Press **Ctrl+R** to check sorting, the empty list, and out-of-bounds lookups.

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
