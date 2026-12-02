## After a level change, tell which result to use

Capybara heads for the Orange-Scent Hot Spring first, then turns toward the Tender Grass Slope while waiting for the backdrop. The hot spring's result might arrive last. Give every load a new **request number**, and have the job bring the original number back when it reports. The game only accepts a result whose number matches the current request.

| Where the game is | What the game does |
| --- | --- |
| Start request 1, loading the Orange-Scent Hot Spring | Note 1, and draw the straw-mat backdrop first |
| Start request 2, loading the Tender Grass Slope | Note 2 instead, and draw the Tender Grass Slope's stand-in picture first |
| Receive request 2's backdrop | Accept it and swap in the Tender Grass Slope backdrop |
| Receive request 1's success or failure | Skip it, and the game keeps showing the Tender Grass Slope |

> ⚠️ Intuition trap
>
> The last message to arrive may come from the earliest request. Even if the player leaves and goes straight back to the same level, the two requests need different numbers. Compare the numbers first, then read the success or failure.

---

## Tell background jobs to wrap up when leaving

A job still running at a level change may finish as usual. The game can first skip its report by checking the number. When leaving the game, though, give the background job a chance to end, then use Lesson 57's `join` to wait until it has wrapped up.

Below, the game uses `Command` to send a "check assets" or "stop work" command. The background can wait for commands with `recv()`. It waits until a message arrives or the channel disconnects, so use it only on this background thread. After the background finishes one check, it sends the request number and size back through another channel. When it receives `Stop`, all the work queued before it is already done.

Press **Ctrl+R** and watch the game take the last report back after `join`. You can switch to `src/loader.rs` to see how the background handles commands.

```cargo
// file: Cargo.toml
[package]
name = "hot_spring_loader"
version = "0.1.0"
edition = "2021"
// file: src/main.rs
mod loader;

use loader::Command;
use std::sync::mpsc;
use std::thread;

fn main() {
    let (commands, inbox) = mpsc::channel();
    let (reports, outbox) = mpsc::channel();
    let worker = thread::spawn(move || loader::run(inbox, reports));

    commands.send(Command::Check(1, vec![4, 6])).unwrap();
    commands.send(Command::Stop).unwrap();
    worker.join().expect("loading job stopped");

    let (request, size) = outbox.try_recv().unwrap();
    println!("Done: request {request} checked {size} units");
    assert_eq!(outbox.try_recv(), Err(mpsc::TryRecvError::Disconnected));
}
// file: src/loader.rs
use std::sync::mpsc::{Receiver, Sender};

pub enum Command {
    Check(u32, Vec<usize>),
    Stop,
}

pub fn run(inbox: Receiver<Command>, reports: Sender<(u32, usize)>) {
    while let Ok(command) = inbox.recv() {
        match command {
            Command::Check(request, parts) => {
                let size = parts.iter().sum::<usize>();
                if reports.send((request, size)).is_err() {
                    break;
                }
            }
            Command::Stop => break,
        }
    }
}
```

This kind of notice waits for the job to read it. If a single job is long, you can split it into short steps and try to receive a stop notice on another channel between steps. While the screen still needs to keep updating, let the loop keep running first, and `join` only once you leave the update loop.

---

## Try it yourself

Finish `apply_report`. The `Message` it receives carries a request number and a loading result. If the number differs from the current `request`, leave things as they are. If it's the same, a success swaps in the backdrop that arrived, and a failure keeps the reason so the screen uses the stand-in backdrop. Resetting the screen at a level change is the caller's job. Press **Ctrl+R** to check.

```exercise
#[derive(Debug, PartialEq)]
enum Scenery {
    Loading,
    Ready(String),
    Fallback(String),
}

struct Level {
    request: u32,
    scenery: Scenery,
}

struct Message {
    request: u32,
    result: Result<String, String>,
}

fn apply_report(level: &mut Level, message: Message) {
    todo!()
}
```

```check
fn main() {
    let mut level = Level { request: 2, scenery: Scenery::Loading };
    apply_report(&mut level, Message {
        request: 1,
        result: Ok(String::from("Orange-Scent Hot Spring")),
    });
    assert_eq!(level.scenery, Scenery::Loading);

    apply_report(&mut level, Message {
        request: 2,
        result: Ok(String::from("Tender Grass Slope")),
    });
    apply_report(&mut level, Message {
        request: 1,
        result: Err(String::from("hot-spring backdrop file missing")),
    });
    assert_eq!(level.scenery, Scenery::Ready(String::from("Tender Grass Slope")));

    level.request = 3;
    level.scenery = Scenery::Loading;
    apply_report(&mut level, Message {
        request: 3,
        result: Err(String::from("hot-spring backdrop file missing")),
    });
    assert_eq!(level.scenery, Scenery::Fallback(String::from("hot-spring backdrop file missing")));
}
```

```solution
#[derive(Debug, PartialEq)]
enum Scenery {
    Loading,
    Ready(String),
    Fallback(String),
}

struct Level {
    request: u32,
    scenery: Scenery,
}

struct Message {
    request: u32,
    result: Result<String, String>,
}

fn apply_report(level: &mut Level, message: Message) {
    if message.request == level.request {
        level.scenery = match message.result {
            Ok(name) => Scenery::Ready(name),
            Err(reason) => Scenery::Fallback(reason),
        };
    }
}
```

---

## Project | A text game with background loading

In your own Cargo game project, connect Lesson 61's `tick` with this lesson's `apply_report`. Each round, read the steps, update the position, try to receive one loading result, then print the position and the backdrop. At a level change, switch the request number and set the backdrop state back to `Loading`.

Use two channels to connect the background job. One sends loading commands that include the request number to the background, and the other sends results carrying the same number back to the game. Have the background look up data by level name; for now, strings prepared in the code can stand in for files. Send `Stop` when you leave the loop, then collect the thread. Try it with `cargo run`, then check the following cases with `cargo test`.

- With an empty channel, one step still shows the position change and the stand-in backdrop. Then put in the backdrop, and the next frame can swap it in.
- Put in the new level's success message first, then the old level's failure message. Run two frames in a row, and both frames should show the new level. When a failure message belongs to the current request, it should show the stand-in backdrop and the reason.
- To verify wrapping up, send one loading command, then `Stop`. Once `join` succeeds, check that you received the report for the earlier command, then confirm the report channel is closed. The background alone keeps the report sender, which is what lets you detect the closing after it ends.

---

## What to take with you

Take loading the Orange-Scent Hot Spring. If the file reader makes the caller wait the whole time, or unpacking the picture takes a long run of calculations, you can hand the work to a background thread and send the result back when it's done. If the reader can pause the work and send a notice when data is ready to read, you can use `async` to express that wait and give the time to other work on the same thread. The two approaches can work together, for example using `async` to wait for data and then handing the time-consuming picture calculation to another thread.

In any language, you have to decide who keeps the data, when it can be changed, who can keep working while you wait, and how to treat late and failed results at a level change or on exit. Handling a limited number of messages per round and numbering requests also work for a search screen where the query keeps changing.

Rust uses ownership and borrowing rules to check who can use data, and across threads it uses `Send` and `Sync` to limit which values and references can be handed over. Shared changes can be taken in turns with `Mutex`, and work that can afford to wait can be handed to an executor as a `Future`.
