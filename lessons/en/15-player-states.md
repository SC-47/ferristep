## Store one state at a time

Capybara sets off in the Hot-Spring Towel Cape, takes a running start, and jumps. The game shows one state at a time: standing, jumping, dead, or reviving. An **enum** lists the possible choices in one type. Define it with `enum`. Each choice is a **variant**. `State::Jumping` picks the `Jumping` variant of `State`.

A variant can carry extra data. The integer in `Reviving(i32)` is how many seconds are left. A struct keeps its fields together, while an enum value picks a single variant. Follow the code and track what's stored after each assignment.

```
enum State {
    Standing,
    Jumping,
    Dead,
    Reviving(i32),
}

let mut state = State::Standing;
state = State::Jumping;
state = State::Dead;
state = State::Reviving(3);
```

> ⚠️ Intuition trap
>
> Seeing four names together can make them look like four separate slots. Each assignment here replaces the previous state. After choosing `Reviving(3)`, the state is reviving with 3 seconds left.

---

## Read the countdown with match

`match` checks a value against **patterns** in order. Each branch puts a pattern before `=>` and what to do after it. Rust runs the first branch whose pattern matches. In `State::Reviving(seconds)`, `seconds` is the name for the number inside that variant.

```rust
enum State {
    Standing,
    Jumping,
    Dead,
    Reviving(i32),
}

fn show(state: State) {
    match state {
        State::Standing => println!("Standing"),
        State::Jumping => println!("Jumping"),
        State::Dead => println!("Dead"),
        State::Reviving(seconds) => println!("Reviving in {seconds} seconds"),
    }
}

fn main() {
    show(State::Standing);
    show(State::Jumping);
    show(State::Dead);
    show(State::Reviving(3));
}
```

Change the final 3 to 1. Guess which branch will run, then press **Ctrl+R**. Like the decision in lesson 04, this chooses a branch. This time, the branch can also read the countdown.

---

## What happens if you miss a case?

Press **Ctrl+R**. Look for the variant with no branch in the diagnostic.

```should_fail
enum State {
    Standing,
    Jumping,
    Dead,
    Reviving(i32),
}

fn main() {
    let state = State::Standing;
    match state {
        State::Standing => println!("Standing"),
        State::Jumping => println!("Jumping"),
        State::Reviving(seconds) => println!("Reviving in {seconds} seconds"),
    }
}
```

> ⚠️ Intuition trap
>
> This run passes in `Standing`, so it might seem safe to leave out `Dead`. Rust checks all possible values of the type. `E0004` points out that `State::Dead` is missing. Add its branch and all four states will have something to do.

---

## Try it yourself

The player starts a countdown at the saved respawn point. Complete `tick` so it takes the old state and returns the state one second later. Only the reviving state changes. With at least 2 seconds left, subtract 1. With 1 second or less left, switch to standing. Return the other three states as they are.

In the checks, `_` can go where a pattern goes and match any value that hasn't been matched yet. Use it to return `false` if you reach an unexpected branch.

```exercise
enum State {
    Standing,
    Jumping,
    Dead,
    Reviving(i32),
}

fn tick(state: State) -> State {
    todo!()
}
```

```check
fn main() {
    let seconds = match tick(State::Reviving(3)) {
        State::Reviving(seconds) => seconds,
        _ => -1,
    };
    assert_eq!(seconds, 2);
    let standing = match tick(State::Reviving(1)) {
        State::Standing => true,
        _ => false,
    };
    assert_eq!(standing, true);
    let dead = match tick(State::Dead) {
        State::Dead => true,
        _ => false,
    };
    assert_eq!(dead, true);
    let jumping = match tick(State::Jumping) {
        State::Jumping => true,
        _ => false,
    };
    assert_eq!(jumping, true);
    let standing = match tick(State::Standing) {
        State::Standing => true,
        _ => false,
    };
    assert_eq!(standing, true);
}
```

```solution
enum State {
    Standing,
    Jumping,
    Dead,
    Reviving(i32),
}

fn tick(state: State) -> State {
    match state {
        State::Standing => State::Standing,
        State::Jumping => State::Jumping,
        State::Dead => State::Dead,
        State::Reviving(seconds) => {
            if seconds > 1 {
                State::Reviving(seconds - 1)
            } else {
                State::Standing
            }
        }
    }
}
```
