## How far a borrowed name can be used

Lesson 10 borrowed data, and lesson 11 used `&str` to borrow text. Now the selection screen needs to show a borrowed name. If a look is chosen, it borrows the look's name, and if not, it borrows the weapon's original name. Each name is kept by its own original `String`.

The range where a reference can legally be used is called its **lifetime**. Suppose the screen borrowed a name from an inner block. After leaving the block, the name's owner has been reclaimed. Even if the screen's variable was declared earlier, you can't use that borrowed name outside the block.

---

## Mark the borrowing relationship with the same name

`<'a>` declares a lifetime name, read as “lifetime a”. It goes after the function name, just like lesson 52 declared a type parameter after the function name. `&'a str` is a `&` followed by that name.

The function marks the borrows in both inputs and the return value with the same `'a`. This means the return value can only be used within the range where both inputs are valid. The two `String`s can be created or reclaimed at different times. At each call, Rust checks this condition against where the borrows and uses actually are.

```rust
fn display_name<'a>(
    original: &'a str,
    look: Option<&'a str>,
) -> &'a str {
    match look {
        Some(name) => name,
        None => original,
    }
}

fn main() {
    let original = String::from("Orange Dart");
    let look = String::from("Sugarcane Sword");
    println!("{}", display_name(&original, Some(&look)));
    println!("{}", display_name(&original, None));
}
```

If only one input is borrowed, as in `fn name(text: &str) -> &str`, Rust can automatically tie the returned borrow to that input. Here the result might be borrowed from either input, so writing out the relationship lets the call site check it.

---

## Expected compile failure: the name is reclaimed first

First find which closing brace reclaims `look`, then press **Ctrl+R**. The walkthrough points at the line that borrows, and the original diagnostic also marks where the value is reclaimed and where it's used afterward.

```should_fail
fn display_name<'a>(base: &'a str, look: Option<&'a str>) -> &'a str {
    match look {
        Some(name) => name,
        None => base,
    }
}

fn main() {
    let original = String::from("Orange Dart");
    let shown;
    {
        let look = String::from("Sugarcane Sword");
        let name: &str = &look;
        shown = display_name(&original, Some(name));
    }
    println!("{shown}");
}
```

> ⚠️ Intuition trap
>
> Adding `'a` only describes the borrowing relationship. Here, if you move the print into the inner block, you can use `look` before it's reclaimed. You can also create `look` in the outer scope, so it's still there when you print.

---

## Try it yourself

Finish `preview_name`. If a look is chosen, borrow back the look's name, and if not, borrow back the weapon's name. `'a` is already declared, so put it into the reference types of both inputs and the return value, then fill in the function body. Reuse the text passed in. Press **Ctrl+R** to check.

```exercise
fn preview_name<'a>(weapon: &str, look: Option<&str>) -> &str {
    todo!()
}
```

```check
fn main() {
    let weapon = String::from("Orange Dart");
    let look = String::from("Sugarcane Sword");
    let chosen: &str = preview_name(&weapon, Some(&look));
    assert_eq!(chosen, look.as_str());
    assert!(std::ptr::eq(chosen, look.as_str()));

    let fallback = preview_name(&weapon, None);
    assert_eq!(fallback, weapon.as_str());
    assert!(std::ptr::eq(fallback, weapon.as_str()));
}
```

```solution
fn preview_name<'a>(weapon: &'a str, look: Option<&'a str>) -> &'a str {
    match look {
        Some(name) => name,
        None => weapon,
    }
}
```

In your own Cargo project, test the screen with a look chosen and without one. Create one look name in an inner block and finish displaying it inside that block.
