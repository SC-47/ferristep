## Choose who keeps the data

Lesson 29 used `Box` to keep the next node, and lesson 30 used `Rc` to let two places share a node. Types like these let a program reach data elsewhere through one value, and they also manage who keeps or borrows that data. They're often called **smart pointers**.

| What the game needs | Choice | When is the data reclaimed? |
| --- | --- | --- |
| Each piece of gear is kept by its own character, with the gear on the heap | `Box<T>` | When the box that keeps it is reclaimed |
| The character and the preview read the same look settings in one flow of execution | `Rc<T>` | When the last `Rc` holding it is reclaimed |

A simple piece of gear can also go straight into a character's field. With `Box::new`, the box keeps a value on the heap. Move the box to another variable and the job of keeping it moves along with it. `Rc::clone(&look)` adds another co-owner and raises the count, so both sides point at the same settings.

> ⚠️ Intuition trap
>
> If you only share for reading, `Rc<T>` is enough. Shared settings also have a moment when they're reclaimed. When the preview closes, the character can still read them, and once the character lets go too, the settings can be reclaimed.

---

## To change it, shorten the borrow

If both the character and the preview need to see updates, you can put a `RefCell<T>` inside an `Rc`. Lesson 30 used `borrow()` to borrow for reading and `borrow_mut()` to borrow for changing. `RefCell` checks the borrows **while the program runs**, and it still follows lesson 10's rule: many places can borrow to read at the same time, or only one place can borrow to change. When they conflict, these two methods make the program abort (panic).

Press **Ctrl+R** and see how the preview sees the same settings the character changed. Imagine moving the change step a line earlier, into the block where the read borrow is still alive. At which step would they conflict?

```rust
use std::cell::RefCell;
use std::rc::Rc;

fn main() {
    let weapon = Box::new(String::from("Orange Dart"));
    let player_look = Rc::new(RefCell::new(String::from("Sugarcane Sword")));
    let preview_look = Rc::clone(&player_look);

    println!("Gear: {}", *weapon);
    {
        let old_look = preview_look.borrow();
        println!("Before: {}", *old_look);
    }
    {
        let mut look = player_look.borrow_mut();
        *look = String::from("Orange Peel Sugarcane Sword");
    }
    println!("Preview after the update: {}", *preview_look.borrow());
}
```

The thing shared here is the name setting for the preview screen. When a small block ends, the borrowed value is reclaimed, which ends that borrow. If you're holding a value returned from `borrow()` and haven't used it yet, the read borrow lasts until that value is reclaimed.

```text
Preview reads ── block ends → Character changes ── block ends → Preview reads again
```

---

## Try it yourself

Finish `share_look` and `change_look`. The first lets the preview share the same look settings the character holds, and the second borrows briefly to change, updates the name, and ends the borrow. Both methods must keep the settings in the character's hands. Press **Ctrl+R** to check.

```exercise
use std::cell::RefCell;
use std::rc::Rc;

fn share_look(player: &Rc<RefCell<String>>) -> Rc<RefCell<String>> {
    todo!()
}

fn change_look(player: &Rc<RefCell<String>>, name: String) {
    todo!()
}
```

```check
fn main() {
    let player = Rc::new(RefCell::new(String::from("Sugarcane Sword")));
    let preview = share_look(&player);
    assert!(Rc::ptr_eq(&player, &preview));
    assert_eq!(preview.borrow().as_str(), "Sugarcane Sword");

    change_look(&player, String::from("Orange Peel Sugarcane Sword"));
    assert_eq!(player.borrow().as_str(), "Orange Peel Sugarcane Sword");
    assert_eq!(preview.borrow().as_str(), "Orange Peel Sugarcane Sword");

    change_look(&preview, String::from("Sugarcane Sword"));
    assert_eq!(player.borrow().as_str(), "Sugarcane Sword");
}
```

```solution
use std::cell::RefCell;
use std::rc::Rc;

fn share_look(player: &Rc<RefCell<String>>) -> Rc<RefCell<String>> {
    Rc::clone(player)
}

fn change_look(player: &Rc<RefCell<String>>, name: String) {
    let mut current = player.borrow_mut();
    *current = name;
}
```

In your own Cargo project, create two characters and give each a weapon it keeps itself. Let the first character and the preview share look settings, then test that the preview sees the update and that the second character's settings and gear keep their original values.
