## Put a character's details in fields

Last lesson, Capybara bought an Orange Dart and tried on a Hot-Spring Towel Cape. Now your side-scroller needs to remember each character's name, health, and XP together. A **struct** is a type that groups related values. Define it with `struct`. Each named part is a **field** with its own type.

Use `Player { ... }` to create a player. Put each field name before its colon and the value after it. Later you can read a field with a dot, as in `hero.hp`.

```rust
struct Player {
    name: String,
    hp: i32,
    xp: i32,
}

fn main() {
    let mut hero = Player {
        name: String::from("Capybara"), hp: 6, xp: 2,
    };
    let friend = Player {
        name: String::from("Little Capy"), hp: 8, xp: 0,
    };
    hero.hp = 7;
    println!("{}: health {}, XP {}", hero.name, hero.hp, hero.xp);
    println!("{}: health {}, XP {}", friend.name, friend.hp, friend.xp);
}
```

> ⚠️ Intuition trap
>
> Both players have a field called `name`, but each `Player { ... }` creates its own set of values. Try replacing `hero.hp = 7` with `hero.name = String::from("Captain Soak")`. Guess which printed name will change, then press **Ctrl+R**.

---

## Read or update gear with methods

A **method** is a function that belongs to a type and that you can call on a value with a dot. Write these functions in an `impl Gear` block alongside the `Gear` definition. In `dart.show()`, `self` is the gear on the left of the dot. Think back to parameters from lesson 06 and borrowing from lesson 10: `&self` borrows it to read, and `&mut self` borrows it to change. The dot call does the borrowing for you. To borrow the original value to change it, declare it with `let mut`.

```rust
struct Gear {
    name: String,
    price: i32,
    durability: i32,
}

impl Gear {
    fn show(&self) {
        println!("{}: {} coins, durability {}", self.name, self.price, self.durability);
    }

    fn repair(&mut self, points: i32) {
        self.durability = self.durability + points;
    }
}

fn main() {
    let mut dart = Gear {
        name: String::from("Orange Dart"), price: 6, durability: 3,
    };
    dart.show();
    dart.repair(2);
    dart.show();
}
```

In `dart.repair(2)`, the 2 goes to `points`. Guess what durability the final inspection will show, then run it. `dart` still owns all the gear data.

---

## Read the impl Solution you see on coding sites

Coding challenge sites often start you off with `impl Solution` and ask you to fill in a function. The line `struct Solution;` declares a type with no fields so this example can run on its own. `pub` lets other parts of the program call the function.

`heal_amount` has no `self` parameter, so you can call it without creating a player. For a function in an `impl` block with no `self`, use `Type::function(arguments)`. The `String::from` from lesson 08 works the same way.

```rust
struct Solution;

impl Solution {
    pub fn heal_amount(hp: i32, limit: i32) -> i32 {
        limit - hp
    }
}

fn main() {
    println!("{} points short of full health", Solution::heal_amount(6, 10));
}
```

On a coding site, the site calls your function using the name and parameters it specifies.

---

## Try it yourself

Capybara takes a break at the hot spring. Complete `heal`, using a mutable borrow to add `points` to health. This time, recovery is between 0 and 10 points and each player has their own `max_hp`. Calculate the new health, then use an `if` from lesson 04 to pick the result or cap it at the limit. Press **Ctrl+R** to check normal healing, the full-health limit, and the other player's health.

```exercise
struct Player {
    hp: i32,
    max_hp: i32,
}

impl Player {
    fn heal(&mut self, points: i32) {
        todo!()
    }
}
```

```check
fn main() {
    let mut hero = Player { hp: 4, max_hp: 10 };
    let mut friend = Player { hp: 6, max_hp: 8 };
    hero.heal(2);
    assert_eq!(hero.hp, 6);
    hero.heal(9);
    assert_eq!(hero.hp, 10);
    assert_eq!(friend.hp, 6);
    friend.heal(3);
    assert_eq!(friend.hp, 8);
    assert_eq!(hero.hp, 10);
}
```

```solution
struct Player {
    hp: i32,
    max_hp: i32,
}

impl Player {
    fn heal(&mut self, points: i32) {
        let healed = self.hp + points;
        if healed > self.max_hp {
            self.hp = self.max_hp;
        } else {
            self.hp = healed;
        }
    }
}
```
