## First agree on what a piece of gear can do

Part 6 is about **transmog**. Capybara can change how a weapon looks on screen while still using its original attack bonus. The first step is to let the game ask a piece of gear for its bonus.

Lesson 14 used methods to work with structs, and lesson 44 let other modules use data through public methods. Now the Orange Dart weapon and the Slow Reed Knot charm have different fields, but the results screen only asks one thing: “How many attack points do you add?” Writing down only what the results screen asks, and leaving the details to each kind of gear, is **abstraction** here. In Rust, you write that shared agreement as a **trait**.

---

## Each kind of gear keeps the agreement

`trait AttackBonus` lists the method that has to be provided. `fn attack_bonus(&self) -> i32;` ends with a semicolon, and it promises to borrow the gear and return an integer. `impl AttackBonus for Weapon` then fills in the method body for weapons. This is called **implementing** a trait.

Work out which two numbers will print first, then press **Ctrl+R**. See how the two calls map to different fields.

```rust
trait AttackBonus {
    fn attack_bonus(&self) -> i32;
}

struct Weapon {
    sharpness: i32,
}

struct Charm {
    woven_bonus: i32,
}

impl AttackBonus for Weapon {
    fn attack_bonus(&self) -> i32 {
        self.sharpness
    }
}

impl AttackBonus for Charm {
    fn attack_bonus(&self) -> i32 {
        self.woven_bonus
    }
}

fn main() {
    let dart = Weapon { sharpness: 8 };
    let reed = Charm { woven_bonus: 2 };
    println!("Orange Dart +{}", dart.attack_bonus());
    println!("Slow Reed Knot +{}", reed.attack_bonus());
}
```

> ⚠️ Intuition trap
>
> Both kinds of gear answer the same question. Their fields can differ, and so can how they work it out. Writing a method that just happens to have the same name hasn't told Rust that the type implements `AttackBonus`.

---

## Try it yourself

Fill in both `attack_bonus` methods for the weapon and the charm. The weapon's bonus is its sharpness plus the points from the whetstone, and the charm simply returns the points from its weaving. The numbers in the exercise are all small. Press **Ctrl+R** to check.

```exercise
trait AttackBonus {
    fn attack_bonus(&self) -> i32;
}

struct Weapon {
    sharpness: i32,
    sharpening: i32,
}

struct Charm {
    woven_bonus: i32,
}

impl AttackBonus for Weapon {
    fn attack_bonus(&self) -> i32 {
        todo!()
    }
}

impl AttackBonus for Charm {
    fn attack_bonus(&self) -> i32 {
        todo!()
    }
}
```

```check
fn main() {
    let dart = Weapon { sharpness: 8, sharpening: 3 };
    let spare = Weapon { sharpness: 2, sharpening: 0 };
    let reed = Charm { woven_bonus: 4 };
    let knot = Charm { woven_bonus: 0 };

    assert_eq!(AttackBonus::attack_bonus(&dart), 11);
    assert_eq!(AttackBonus::attack_bonus(&spare), 2);
    assert_eq!(AttackBonus::attack_bonus(&reed), 4);
    assert_eq!(AttackBonus::attack_bonus(&knot), 0);
}
```

```solution
trait AttackBonus {
    fn attack_bonus(&self) -> i32;
}

struct Weapon {
    sharpness: i32,
    sharpening: i32,
}

struct Charm {
    woven_bonus: i32,
}

impl AttackBonus for Weapon {
    fn attack_bonus(&self) -> i32 {
        self.sharpness + self.sharpening
    }
}

impl AttackBonus for Charm {
    fn attack_bonus(&self) -> i32 {
        self.woven_bonus
    }
}
```

Once the exercise passes, bring the agreement and both kinds of gear into your own Cargo project. Use lesson 46's approach to write tests for each kind of gear, then change the field values and confirm that the results code only needs to call the method.
