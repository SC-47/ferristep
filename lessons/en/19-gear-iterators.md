## Write a filter rule

Capybara is about to cross a narrow wooden bridge. List the gear that weighs at most 2 per item. In lesson 05, `for` went through values one at a time. An **iterator** can also hand over one item at a time and lets you set up steps to pick or transform items. `gear.iter()` makes an iterator that borrows the items in the list.

A **closure** is like a little function you can pass to other code to call. In `|item| item.weight <= limit`, the bars enclose the parameter `item`. The expression after them supplies the result when the closure is called. This closure also borrows the existing `limit` from outside.

`filter` takes a closure that returns a `bool` and keeps the items for which it returns `true`. `collect` pulls items from the iterator and gathers the results. Here it makes a `Vec<_>`. The underscore asks Rust to work out the item type, which is a borrow of each selected piece of gear. `sort_by_key` takes a closure to get the value used for sorting. Here, that's the weight.

```rust
struct Gear {
    name: String,
    weight: i32,
}

fn main() {
    let gear = vec![
        Gear { name: String::from("Hot-Spring Towel Cape"), weight: 3 },
        Gear { name: String::from("Orange Dart"), weight: 2 },
        Gear { name: String::from("Soakgrass Ring"), weight: 1 },
    ];
    let limit = 2;
    let mut light: Vec<_> = gear.iter()
        .filter(|item| item.weight <= limit)
        .collect();

    light.sort_by_key(|item| item.weight);
    for item in &light {
        println!("{} weighs {}", item.name, item.weight);
    }
    println!("The original list still holds {} items", gear.len());
}
```

Guess which two items make it through the filter, then which one comes first after sorting.

> ⚠️ Intuition trap
>
> Seeing only two printed items might make it look like the heavy cape was thrown away. `iter()` borrows the original list. `filter` decides which items reach `collect`, and sorting rearranges only the borrows in the new list. The original items stay in their original order.

---

## Take just the defense values and add them up

Capybara has changed gear and wants the total defense. `map` calls a closure to turn each borrowed item into a result, here a copy of its defense number. `sum` adds those numbers as they arrive, like the running total in lesson 05. The `: i32` asks for an integer total.

```rust
struct Gear {
    defense: i32,
}

fn main() {
    let equipped = vec![Gear { defense: 3 }, Gear { defense: 2 }];
    let total: i32 = equipped.iter().map(|item| item.defense).sum();
    println!("Total defense: {total}");
}
```

`filter` and `map` set up steps that run when something like `sum`, `collect`, or a loop pulls values from the iterator. Like the functions in lesson 06, a closure can return the value of an expression, here the one after the bars.

---

## Pair two columns by position

For a gear test, put names in the left column and measured weights in the right column. `zip` walks both columns and pairs their values by position. In `(name, weight)`, the names are the two positions in the pair. A type that groups values in parentheses like this is a **tuple**. Use a pattern to pull the values out.

`enumerate` adds an index starting at 0 to each pair. The loop can use `(index, (name, weight))` to take out the index and then the two values. `into_iter()` takes ownership of the list and hands out its items, while `iter()` borrows them.

```rust
fn main() {
    let names = vec!["Orange Dart", "Hot-Spring Towel Cape", "Soakgrass Ring"];
    let weights = vec![2, 3];
    let pairs = names.into_iter().zip(weights.into_iter());

    for (index, (name, weight)) in pairs.enumerate() {
        println!("Row {}: {name} weighs {weight}", index + 1);
    }
}
```

> ⚠️ Intuition trap
>
> The Soakgrass Ring has a name on the left but no weight on the right. `zip` stops when either column runs out, so only two rows are printed. If the game needs a record for every item, first use `len()` to check that the columns have the same number of entries.

---

## Try it yourself

Both functions borrow the original list with a slice, `&[Gear]`. Complete `light_names`: keep gear whose weight is at or below the limit, use `map` with `item.name.clone()` to copy each name, and collect the copies into a list that owns them. Keep the source order.

For `light_defense`, use the same filter, take the defense values, and add them up. Press **Ctrl+R** to check an item right at the limit, a limit too low for every item, and that all the gear stays in the original list.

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
        Gear { name: String::from("Orange Dart"), weight: 2, defense: 1 },
        Gear { name: String::from("Hot-Spring Towel Cape"), weight: 3, defense: 4 },
        Gear { name: String::from("Soakgrass Ring"), weight: 1, defense: 2 },
    ];
    assert_eq!(light_names(&gear, 2), vec!["Orange Dart", "Soakgrass Ring"]);
    assert_eq!(light_defense(&gear, 2), 3);
    assert_eq!(light_names(&gear, 0).len(), 0);
    assert_eq!(light_defense(&gear, 0), 0);
    assert_eq!(gear.len(), 3);
    assert_eq!(gear[1].name, "Hot-Spring Towel Cape");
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
