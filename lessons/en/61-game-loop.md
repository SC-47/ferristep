## Move the character forward every round

A game repeatedly reads the player's input, updates things like the character, and then prepares the picture. This repeating set of steps is called the **game loop**. The picture prepared in one round is called a **frame**. While the Hot-Spring Stage's backdrop is still loading, show a stand-in picture first so Capybara can keep walking.

| Step in a round | What the text game does |
| --- | --- |
| Read input | Take out the steps to walk this round |
| Update state | Change the character's position, and try to receive a small number of loading messages |
| Prepare the picture | Print the position and the current backdrop name |

Each round, use Lesson 58's `try_recv` to try to receive. When loading succeeds, swap in the backdrop. When it fails, keep the stand-in picture and show the reason. If there's no result for now, you can ask again next round. When you find the channel has disconnected, you can mark those background jobs as finished.

> ⚠️ Intuition trap
>
> If you wait to get the backdrop before updating the character, the input might not respond for a long stretch. If you insist on emptying the channel every round, a flood of messages can also stretch one frame out. Set a limit per round, such as one message, and leave the rest for later frames.

---

## The backdrop isn't here yet, but Capybara keeps walking

Below, a backdrop name is sent in the second frame to pretend the backdrop finishes loading then. Press **Ctrl+R** and look at the first frame's position and the stand-in picture, then see when the backdrop swaps in.

```rust
use std::sync::mpsc;

fn main() {
    let (tx, rx) = mpsc::channel();
    let mut x = 0;
    let mut scenery = "Straw-Mat Backdrop";
    let steps = [1, 1, 0];

    for (frame, step) in steps.into_iter().enumerate() {
        if frame == 1 {
            tx.send("Orange-Scent Hot Spring").unwrap();
        }

        x += step;
        if let Ok(loaded) = rx.try_recv() {
            scenery = loaded;
        }
        println!("Frame {}: position {x}, backdrop {scenery}", frame + 1);
    }
}
```

Sending the message at a fixed second frame lets us reproduce both the "not here yet" picture and the "loaded" one. Once you connect a real background thread, the same update code still works: the sender hands back the result when the job finishes.

---

## Try it yourself

Finish `tick`, which runs one round of updates. Each time, first add `step` to the position, then try to receive at most one message. On a success result, set `Scenery::Ready`. On a failure result, set `Scenery::Fallback` and keep the reason, and the screen can still use the straw-mat backdrop. If no message arrives, keep the current backdrop state. Press **Ctrl+R** to check.

```exercise
use std::sync::mpsc::Receiver;

#[derive(Debug, PartialEq)]
enum Scenery {
    Loading,
    Ready(String),
    Fallback(String),
}

struct Game {
    x: i32,
    scenery: Scenery,
}

fn tick(game: &mut Game, step: i32, rx: &Receiver<Result<String, String>>) {
    todo!()
}
```

```check
fn main() {
    let (tx, rx) = std::sync::mpsc::channel();
    let mut game = Game { x: 0, scenery: Scenery::Loading };

    tick(&mut game, 2, &rx);
    assert_eq!(game.x, 2);
    assert_eq!(game.scenery, Scenery::Loading);

    tx.send(Err(String::from("missing backdrop"))).unwrap();
    tx.send(Ok(String::from("Orange-Scent Hot Spring"))).unwrap();
    tick(&mut game, -1, &rx);
    assert_eq!(game.x, 1);
    assert_eq!(game.scenery, Scenery::Fallback(String::from("missing backdrop")));
    tick(&mut game, 3, &rx);
    assert_eq!(game.x, 4);
    assert_eq!(game.scenery, Scenery::Ready(String::from("Orange-Scent Hot Spring")));

    drop(tx);
    tick(&mut game, 1, &rx);
    assert_eq!(game.x, 5);
    assert_eq!(game.scenery, Scenery::Ready(String::from("Orange-Scent Hot Spring")));
}
```

```solution
use std::sync::mpsc::Receiver;

#[derive(Debug, PartialEq)]
enum Scenery {
    Loading,
    Ready(String),
    Fallback(String),
}

struct Game {
    x: i32,
    scenery: Scenery,
}

fn tick(game: &mut Game, step: i32, rx: &Receiver<Result<String, String>>) {
    game.x += step;
    if let Ok(report) = rx.try_recv() {
        game.scenery = match report {
            Ok(name) => Scenery::Ready(name),
            Err(reason) => Scenery::Fallback(reason),
        };
    }
}
```

In your own Cargo project, connect this round of updates to Lesson 58's receiver. First run the text version with fixed steps and messages, printing the position and the picture. Then hand the sender to a background job and try moving the character before and after the asset finishes.
