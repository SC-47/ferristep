## Leave the type for the call to decide

In lesson 51, weapons and charms could both report an attack bonus. Now you want the total for a list of weapons, and also the total for a list of charms. Both times you start at 0, ask each piece for its bonus, and add up the integers you get.

You can write one set of steps with **generics**. Lesson 06's parameters let the caller pass in different values. This time there's an extra **type parameter** `T`, so the list passed in each call decides the element type. Writing `fn total_bonus<T: AttackBonus>` makes the `AttackBonus` after the colon require that `T` implements this trait. This is called a **trait bound**. That's why the function can call `attack_bonus()` on every element.

---

## Each list has one element type

`&[T]` borrows a run of elements without taking the list. To pass a `Vec` to a parameter like this, just write `&list_variable`. Find the `T` for each of the two calls below, then press **Ctrl+R** to see the totals.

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
    println!("Weapons +{}", total_bonus(&darts));
    println!("Charms +{}", total_bonus(&charms));
}
```

> ⚠️ Intuition trap
>
> A single call has only one `T`. Here the first list is all weapons and the second is all charms. What gets added up is the integer the method returns; `T: AttackBonus` itself only promises that you can ask for a bonus.

---

## A struct can also leave its field type until it's built

`struct Slot<T>` lets the type of a slot's `item` field depend on the value put in. A slot only stores data, so writing `<T>` is enough here. `Slot<Weapon>` and `Slot<Look>` are two different types that hold a weapon and a look. See which slot holds a number and which holds a name, then run it.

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
    let look = Slot { item: Look { name: String::from("Sugarcane Sword") } };
    println!("Bonus +{}, look {}", weapon.item.sharpness, look.item.name);
}
```

---

## Try it yourself

Finish `total_bonus`: borrow a run of gear that can report an attack bonus and work out the total bonus. With no gear, the bonus is 0. You can use the item-by-item adding from the previous page, or the approach from lesson 19. Press **Ctrl+R** to check.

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

In your own Cargo project, use the same function to total the bonuses of both kinds of gear. Test two lists with two pieces of gear each, and then test an empty list.
