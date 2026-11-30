## Keep text or borrow it for a moment

Capybara's gear names and dialogue can live in a `String`. A function that only needs to read can take `&str`, a **borrowed piece of text**. It keeps track of which part to read. The quoted text from lesson 01 already has type `&str`. To lend a `String` to a function like this, write `&name` and Rust will pass it as an `&str`.

```rust
fn show(line: &str) {
    println!("{line}");
}

fn main() {
    let name = String::from("Orange Dart");
    let english = String::from("Wooden Sword");
    show(&name);
    show(&english);
    show("Shopkeeper: Shall I repair that dart?");
}
```

Guess the order in which the three lines will appear. The two `String` values still have their original owners after the calls.

---

## Read one character at a time

`chars()` lets `for` take one `char` at a time, like taking one number at a time in lesson 05. A Rust `char` represents a **Unicode scalar value**. Unicode assigns numbers to letters and symbols, so “★” and `A` each have their own number. What looks like one character on screen can sometimes be made of several scalar values.

```rust
fn main() {
    let name = "★A";
    let mut count: usize = 0;
    for letter in name.chars() {
        println!("{letter}");
        count = count + 1;
    }
    println!("{count} characters");
}
```

Use `chars()` to see “★” and `A` one at a time. How many times would the loop run if you kept only “★”?

---

## Count the bytes

A **byte** is a unit for measuring data in memory. An **encoding** specifies how to represent text as bytes. Rust strings use **UTF-8**. Each **ASCII** character, such as a basic English letter, digit, or punctuation mark, takes one byte in UTF-8.

`as_bytes()` borrows the encoded bytes. Add `.len()` to count how many there are.

```rust
fn main() {
    let name = "★A";
    let bytes = name.as_bytes();
    println!("{name} takes {} bytes", bytes.len());
}
```

| Text | Unicode scalar values | UTF-8 bytes |
| --- | --- | --- |
| `A` | 1 | 1 |
| ★ | 1 | 3 |
| ★A | 2 | 4 |

> ⚠️ Intuition trap
>
> “★” looks like one symbol, but it takes three bytes to store. A cut after one byte would land in the middle of it. After three bytes you're at the **character boundary** between “★” and `A`, where you can safely split the string.

---

## Try it yourself

Complete the two functions that borrow gear names. Loop over `chars()` to count the characters, then use `as_bytes().len()` to count bytes. Press **Ctrl+R** to check empty text, all-ASCII text, and text containing other Unicode symbols.

```exercise
fn character_count(name: &str) -> usize {
    todo!()
}

fn byte_count(name: &str) -> usize {
    todo!()
}
```

```check
fn main() {
    assert_eq!(character_count(""), 0);
    assert_eq!(byte_count(""), 0);
    assert_eq!(character_count("Sword"), 5);
    assert_eq!(byte_count("Sword"), 5);
    assert_eq!(character_count("★A"), 2);
    assert_eq!(byte_count("★A"), 4);
    assert_eq!(character_count("★⚑☀"), 3);
    assert_eq!(byte_count("★⚑☀"), 9);
}
```

```solution
fn character_count(name: &str) -> usize {
    let mut count = 0;
    for _letter in name.chars() {
        count = count + 1;
    }
    count
}

fn byte_count(name: &str) -> usize {
    name.as_bytes().len()
}
```
