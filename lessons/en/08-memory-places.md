## Where a function keeps its temporary values

Capybara walks into a shop. The price is 8 coins, and today's discount is 2 coins. A computer keeps the values a program uses in **memory**. Let's draw where the values for this checkout calculation go.

```rust
fn checkout(price: i32) -> i32 {
    let discount = 2;
    price - discount
}

fn main() {
    let total = checkout(8);
    println!("Total: {total} coins");
}
```

The **stack** is memory a function uses while it runs. Think of each call as adding a layer for its parameters and temporary values. Use this diagram to trace a call like the ones in lesson 06.

| When | Lower stack layer: `main` | Upper stack layer: `checkout` |
| --- | --- | --- |
| While calculating the price | Waiting for the total | `price` is 8, `discount` is 2 |
| After checkout returns | `total` is 6 | This layer has been freed |

---

## Find room for a longer name

**Allocating** means asking the computer for some memory to use. The **heap** is where a program can allocate a separate block of memory. A piece of text is called a **string**, and `String` is a Rust type that can hold text. Here, `String::from("…")` allocates space on the heap and puts the quoted text there.

```rust
fn main() {
    let name = String::from("Meadow Shop's Orange Dart");
    println!("{name}");
}
```

| Temporary space for `main` on the stack | Space allocated on the heap |
| --- | --- |
| `name` keeps track of where the text is and how much space it uses | Meadow Shop's Orange Dart |

> ⚠️ Intuition trap
>
> Since `name` can display the whole string, it might look like all the text fits in its stack slot. The small value there records where the text lives. Look in the right-hand column for the text itself.

---

## Free memory at the closing brace

**Scope** is the part of the program where you can use a name. The inner block's `name` can be used from its declaration to the closing brace of that block. The outer `price` already exists before the inner block begins, so it's still available afterward.

```rust
fn main() {
    let price = 8;
    {
        let name = String::from("Meadow Shop's Orange Dart");
        println!("{name}");
    }
    println!("List price: {price} coins");
}
```

At the end of the inner block, Rust frees the heap space used by the `String`. Programs can manage memory in different ways. Some require the programmer to return it manually. Others find and free unused data while they run. In this Rust example, the block's scope determines when the memory is freed.

> ⚠️ Intuition trap
>
> The price calculation might already be finished while Capybara can still see the shop. To know when memory gets freed, look at which block the program has finished. The screen can stay the same.

---

## Try it yourself

Only the inner block uses the discount, so move it there. Subtract it from the outer `price` and have the braces produce the result for `total`. Return `total` on the last line of the outer block. Press **Ctrl+R** to check that a price of 8 comes down to 6. The check also tries another price.

```exercise
fn checkout(price: i32) -> i32 {
    let total = {
        todo!()
    };
    let discount = 2;
    todo!()
}
```

```check
fn main() {
    assert_eq!(checkout(8), 6);
    assert_eq!(checkout(12), 10);
}
```

```solution
fn checkout(price: i32) -> i32 {
    let total = {
        let discount = 2;
        price - discount
    };
    total
}
```
