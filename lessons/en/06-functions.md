## Give a set of steps a name

A **function** is a named piece of code that you can run when you need it. Let's call the steps for calculating damage `damage`. To run the function, use its name and parentheses, as in `damage(5, 2)`. This is called **calling** the function.

```rust
fn damage(attack: i32, defense: i32) -> i32 {
    let difference = attack - defense;
    if difference < 0 {
        0
    } else {
        difference
    }
}

fn main() {
    println!("{}", damage(5, 2));
    println!("{}", damage(2, 5));
}
```

The line starting with `fn` names the function and describes the data it needs. The names `attack` and `defense` inside the parentheses are **parameters**. A call supplies their values in that order. The `-> i32` says the function sends back an `i32` integer, its **return value**.

The program still starts in `main`. The first call gives 5 to `attack` and 2 to `defense`. The second uses a smaller attack and a larger defense. Guess the result of each call.

---

## Return a result from the last line

You can also name the calculation for how many battles it takes to level up. Here, `xp` is the current XP and `gain` is the XP per battle, which must be at least 1. The last line, `battles`, has no semicolon, so the function passes that number back to the caller.

```rust
fn battles_to_level(mut xp: i64, gain: i64) -> i32 {
    let mut battles = 0;
    while xp < 12 {
        xp = xp + gain;
        battles = battles + 1;
    }
    battles
}

fn main() {
    let needed = battles_to_level(0, 4);
    println!("{needed} battles to go");
}
```

> ⚠️ Intuition trap
>
> Seeing an answer on screen can feel like the rest of the program has received it too. `println!` displays text. The last line of the function, `battles`, is what gives `needed` its value. Add a semicolon to it and the function no longer returns that number. The compiler will tell you the result doesn't match `-> i32`.

---

## Return early

`return` sends a result back immediately and ends this function call. If defense is higher than attack, return 0 straight away. Otherwise, let the function reach its last line.

```rust
fn damage(attack: i32, defense: i32) -> i32 {
    if attack < defense {
        return 0;
    }
    attack - defense
}

fn main() {
    let hit = damage(5, 2);
    println!("Damage: {hit}");
}
```

Walk through the code with an attack of 1 and a defense of 2. Will it ever reach the subtraction on the last line?

---

## Check a result with an assertion

An **assertion** is a check in your program. `assert_eq!(actual, expected);` compares two values. If they match, the program keeps going. If they differ, it stops and reports both values.

```rust
fn damage(attack: i32, defense: i32) -> i32 {
    if attack < defense {
        return 0;
    }
    attack - defense
}

fn main() {
    assert_eq!(damage(5, 2), 3);
    assert_eq!(damage(1, 2), 0);
    println!("Both damage calculations are correct");
}
```

A normal hit and a fully blocked hit are different cases. Test the numbers right at or across the point where a rule changes. These are **edge cases**. Which assertion catches a damage formula that allows negative damage?

---

## Try it yourself

Complete `damage` so that subtracting defense never produces damage below 0. The starter function `wrong_damage` simply subtracts. Pick a nonnegative attack for `edge_attack` so that with a defense of 2, the wrong formula gives the wrong result and yours gives 0. Then fill the blank in `check_edge` with an `assert_eq!` that tests your formula with those values.

```exercise
fn wrong_damage(attack: i32, defense: i32) -> i32 {
    attack - defense
}

fn damage(attack: i32, defense: i32) -> i32 {
    todo!()
}

fn edge_attack() -> i32 {
    todo!()
}

fn check_edge() {
    todo!();
}
```

```check
fn main() {
    assert_eq!(damage(5, 2), 3);
    assert_eq!(damage(2, 2), 0);
    assert_eq!(damage(1, 2), 0);
    let attack = edge_attack();
    assert_eq!(attack >= 0, true);
    assert_eq!(damage(attack, 2), 0);
    assert_eq!(wrong_damage(attack, 2) < 0, true);
    check_edge();
}
```

```solution
fn wrong_damage(attack: i32, defense: i32) -> i32 {
    attack - defense
}

fn damage(attack: i32, defense: i32) -> i32 {
    if attack < defense {
        return 0;
    }
    attack - defense
}

fn edge_attack() -> i32 {
    1
}

fn check_edge() {
    assert_eq!(damage(edge_attack(), 2), 0);
}
```
