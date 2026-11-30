## Put the steps in order

You're making a tiny adventure game. Capybara heads right along a path and meets its first monster. Which line should the player see first?

Below is a short **program**, a set of instructions for the computer. Guess the order in which the middle two lines will appear, then press **Ctrl+R** or click the run button above the code. **Running** a program means asking the computer to follow its instructions.

```rust
fn main() {
    println!("The adventure begins");
    println!("You meet your first monster");
}
```

Each of the middle lines displays one sentence. Look for the result below the code. Press **N** for the next page or **P** to go back.

---

## What will these three lines show?

Let's add a line for when Capybara enters the meadow. Point to each of the middle three lines from top to bottom and say what it will display. Then press **Ctrl+R** to check.

```rust
fn main() {
    println!("1 The adventure begins");
    println!("2 Capybara enters the meadow");
    println!("3 You meet your first monster");
}
```

> ⚠️ Intuition trap
>
> When someone leaves out a line in a story, you might still guess where Capybara went. This program displays exactly the lines you write. Leave out the middle line and the output jumps from 1 to 3.

---

## Try it yourself

Swap the two lines from the first page. Show “You meet your first monster” first, then “The adventure begins”. In the editor below, replace each `todo!()` with a line of text in straight double quotes, like `"Capybara enters the meadow"`. Treat each `todo!()` as a blank to fill in. Leave the other punctuation in place.

Press **Ctrl+R** to check the order. Then press **N** to start the quiz, use the number keys to pick an answer, and press **Space** to submit. If you miss one, you can try again.

```exercise
fn first_line() -> &'static str {
    todo!()
}

fn second_line() -> &'static str {
    todo!()
}
```

```check
fn main() {
    assert_eq!(first_line(), "You meet your first monster");
    assert_eq!(second_line(), "The adventure begins");
}
```

```solution
fn first_line() -> &'static str {
    "You meet your first monster"
}

fn second_line() -> &'static str {
    "The adventure begins"
}
```
