## Send results back to the game as messages

Lesson 57 used `join()` to wait for a background job to end. Now we want to receive a result only when the job sends one, and update Capybara's position in the meantime if there isn't one yet.

A **channel** is a tool that lets one part of a program send data and another part take it. Calling `std::sync::mpsc::channel()` creates a channel and gives you a pair of values `(tx, rx)`: the sending end and the receiving end. A channel keeps messages that haven't been taken yet, in the order they were sent.

Use `tx.send(value)` to hand a value to the channel. When you send a `String`, for example, ownership moves along with it. Success only means the message went into the channel. The receiving end may not have read it yet. If the receiving end has already been dropped, `send` returns an error.

---

## First see whether this round has anything

`rx.try_recv()` tries to take one message and returns right away with this attempt's result. The message itself is also a `Result`, telling whether loading worked. First tell whether there is a message, then look at what it says.

| What you receive | What the game can do |
| --- | --- |
| `Ok(Ok(look))` | Show the look it received |
| `Ok(Err(reason))` | Show a stand-in look and note the loading error |
| `Err(TryRecvError::Empty)` | No message right now, so update the character this round |
| `Err(TryRecvError::Disconnected)` | No messages left, and every sender has been dropped |

> ⚠️ Intuition trap
>
> `Empty` only says there's no news right now. You can look again next round. Even after the last sender is dropped, the channel hands over the queued messages first and only then reports `Disconnected`.

---

## The background sends, the main thread shows

Below, fixed data stands in for reading a file. The background job sends one success and one failure. So that every run prints the same thing, this demo receives only after the job has ended. When the game loop is actually running, it tries to receive once per round, and Lesson 61 will wire that flow together.

```rust
use std::sync::mpsc;
use std::thread;

fn main() {
    let (tx, rx) = mpsc::channel::<Result<String, &str>>();
    let job = thread::spawn(move || {
        tx.send(Ok(String::from("Orange-Lamp Sugarcane Sword"))).unwrap();
        tx.send(Err("hot-spring backdrop not found")).unwrap();
    });

    job.join().expect("loading job stopped");
    for _ in 0..2 {
        match rx.try_recv().unwrap() {
            Ok(look) => println!("Look: {look}"),
            Err(reason) => println!("Loading failed: {reason}"),
        }
    }
}
```

---

## Try it yourself

`read_report` takes a borrow of the channel and tries to receive only one message each time. The starter code uses `Report` to give each outcome a name. When a success or failure message arrives, put it in the matching kind. If there's no message for now, return `Waiting`, and if the channel has been disconnected, return `Closed`. Press **Ctrl+R** to check.

The check uses `drop(tx)` to drop the sender on purpose. That way the channel disconnects at exactly the moment we choose.

```exercise
use std::sync::mpsc::{Receiver, TryRecvError};

#[derive(Debug, PartialEq)]
enum Report {
    Loaded(String),
    Failed(String),
    Waiting,
    Closed,
}

fn read_report(rx: &Receiver<Result<String, String>>) -> Report {
    todo!()
}
```

```check
fn main() {
    let (tx, rx) = std::sync::mpsc::channel();
    assert_eq!(read_report(&rx), Report::Waiting);
    tx.send(Ok(String::from("Orange-Lamp Sugarcane Sword"))).unwrap();
    tx.send(Err(String::from("missing backdrop"))).unwrap();
    assert_eq!(read_report(&rx), Report::Loaded(String::from("Orange-Lamp Sugarcane Sword")));
    drop(tx);
    assert_eq!(read_report(&rx), Report::Failed(String::from("missing backdrop")));
    assert_eq!(read_report(&rx), Report::Closed);
}
```

```solution
use std::sync::mpsc::{Receiver, TryRecvError};

#[derive(Debug, PartialEq)]
enum Report {
    Loaded(String),
    Failed(String),
    Waiting,
    Closed,
}

fn read_report(rx: &Receiver<Result<String, String>>) -> Report {
    match rx.try_recv() {
        Ok(Ok(look)) => Report::Loaded(look),
        Ok(Err(reason)) => Report::Failed(reason),
        Err(TryRecvError::Empty) => Report::Waiting,
        Err(TryRecvError::Disconnected) => Report::Closed,
    }
}
```

In your own Cargo project, have a background job send back Lesson 57's success and failure results. To test the receiving code, first put the messages you want to test onto the channel from the same thread, then call `read_report`. That lets you choose what each attempt will see.
