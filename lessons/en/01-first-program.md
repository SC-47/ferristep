## Where does a program start?

Capybara's game is called “Capybara's Meadow Adventure”. This time we'll show the title and the opening line. Guess which you'll see first, then press **Ctrl+R**.

```rust
fn main() {
    println!("Capybara's Meadow Adventure");
    println!("The adventure begins");
}
```

**Rust** is a language for writing programs. `fn main()` marks the entry point, where the program starts. The braces `{` and `}` enclose the instructions. The computer starts with the first one inside.

`println!` displays the text you put in parentheses and then moves to the next line. Double quotes mark the text itself. The semicolon `;` ends the instruction.

---

## Use a line number to find the missing quote

The **compiler** checks your Rust code and turns it into instructions the computer can run. This example's opening line is missing its closing double quote. Press **Ctrl+R** and see where the compiler points.

```should_fail
fn main() {
    println!("Capybara's Meadow Adventure");
    println!("The adventure begins);
}
```

Line numbers start at 1. The message `main.rs:3:14` points to line 3, column 14, where the opening double quote sits. The `^` marks where to look. When you see `unterminated double quote string`, check the line for a missing closing quote.

> ⚠️ Intuition trap
>
> If you're following a handwritten list, you might finish the first two steps before noticing a mistake in the third. Rust compiles the whole program before it runs. The missing quote prevents even the title line from appearing.

---

## Try it yourself

The line `"The adventure begins` is missing its closing quote. Replace `todo!()` with the whole line of text enclosed in straight double quotes. Press **Ctrl+R** to check the line and display it with `println!`.

```exercise
fn opening_line() -> &'static str {
    todo!()
}
```

```check
fn main() {
    assert_eq!(opening_line(), "The adventure begins");
    println!("{}", opening_line());
}
```

```solution
fn opening_line() -> &'static str {
    "The adventure begins"
}
```
