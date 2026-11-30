## Look up a value by name

Keep a count of the Springside Grass Capybara picks in the meadow. Use each material's name as a **key**, the name you'll look up, and the quantity under that name as its **value**. Rust's `HashMap` stores a table that maps keys to values. Inside the angle brackets, write the key type first and the value type second.

`insert` puts in a key and a value. Use `get` to look up a key. If the key exists, you get to borrow its value. Otherwise, you get `None`. This table owns the names as `String` values, but you can look them up with borrowed text, `&str`. The `use` from lesson 16 lets you refer to the type by its short name `HashMap`.

```rust
use std::collections::HashMap;

fn main() {
    let mut materials: HashMap<String, i32> = HashMap::new();
    materials.insert(String::from("Springside Grass"), 2);
    materials.insert(String::from("Springside Grass"), 1);
    match materials.get("Springside Grass") {
        Some(count) => println!("{count} handfuls in stock"),
        None => println!("Nothing recorded yet"),
    }
}
```

> ⚠️ Intuition trap
>
> Putting in 2 handfuls and then 1 can look like two separate pickups. Calling `insert` a second time with the same key replaces its value with 1. Each key has just one value. To add to the count, start from the value that's already there.

---

## Find the entry, then add one

Use `entry(key)` to find the place for a key, then add `.or_insert(0)`. If the key is missing, this puts in 0 first. Either way, `count` gets a mutable borrow like the one in lesson 10. Use `*` to add one to that value.

```rust
use std::collections::HashMap;

fn pick_up(materials: &mut HashMap<String, i32>, name: &str) {
    let count = materials.entry(String::from(name)).or_insert(0);
    *count = *count + 1;
}

fn main() {
    let mut materials = HashMap::new();
    pick_up(&mut materials, "Springside Grass");
    pick_up(&mut materials, "Springside Grass");
    match materials.get("Springside Grass") {
        Some(count) => println!("Picked up {count} handfuls"),
        None => println!("Nothing recorded yet"),
    }
}
```

Change the second pickup to “Hat Orange” and guess how much Springside Grass is left in the count. Each name gets its own entry.

---

## Remember which skills you've learned

The game identifies skills by unique names. A `HashMap` can look up details by skill name, such as how many tiles Slow Step moves you along the ground. To track the skills the player chose, use a `HashSet` to hold unique values. Use `insert` to add a value and `contains` to check if it's there.

```rust
use std::collections::HashMap;
use std::collections::HashSet;

fn main() {
    let mut steps: HashMap<String, i32> = HashMap::new();
    steps.insert(String::from("Slow Step"), 2);
    steps.insert(String::from("Hot-Spring Hop"), 3);

    let mut learned: HashSet<String> = HashSet::new();
    learned.insert(String::from("Slow Step"));
    learned.insert(String::from("Slow Step"));
    println!("Learned Hot-Spring Hop? {}", learned.contains("Hot-Spring Hop"));
    println!("Skills learned: {}", learned.len());
    match steps.get("Slow Step") {
        Some(distance) => println!("Slow Step moves {distance} tiles forward"),
        None => println!("No details for that skill"),
    }
}
```

> ⚠️ Intuition trap
>
> Two calls to `insert` might feel like learning two skills. The second call gives the set a value it already has, so `HashSet` still holds one copy. Add a different name, like Hot-Spring Hop, to count a second skill.

---

## Try it yourself

`pick_up` receives one pickup. Find the count for the material and add 1. `learn` gets a skill the player chose. Put the name in the learned set. Use `String::from(name)` from lesson 08 to give the map or set a name it can own. Press **Ctrl+R** to check that pickups of the same material add up, different materials keep separate counts, and learning the same skill twice keeps one copy.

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
    pick_up(&mut materials, "Springside Grass");
    pick_up(&mut materials, "Hat Orange");
    pick_up(&mut materials, "Springside Grass");
    assert_eq!(materials.get("Springside Grass"), Some(&2));
    assert_eq!(materials.get("Hat Orange"), Some(&1));
    assert_eq!(materials.len(), 2);

    let mut learned = HashSet::new();
    learn(&mut learned, "Slow Step");
    learn(&mut learned, "Slow Step");
    assert_eq!(learned.len(), 1);
    assert_eq!(learned.contains("Hot-Spring Hop"), false);
    learn(&mut learned, "Hot-Spring Hop");
    assert_eq!(learned.len(), 2);
    assert_eq!(learned.contains("Slow Step"), true);
    assert_eq!(learned.contains("Hot-Spring Hop"), true);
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
