## Let another thread check the assets

Part 7 has Capybara walk around while the game prepares the next level's assets. **Assets** are the data a game uses, such as the Hot-Spring Stage's backdrop picture, the walking sound, and the look picture for the Orange-Lamp Sugarcane Sword. This lesson hands off one job first: checking how big the assets are.

When a program starts at `main`, this flow of steps is called the **main thread**. A **thread** is a series of steps the computer can schedule on its own. One program can have many threads. The computer can let them take turns moving forward, or let them move forward at the same time on different processor cores.

`thread::spawn` takes a closure like the ones in Lesson 19 and has a new thread run the steps inside it. After the call, the main thread can carry on with its own work. It gets back a value that stands for the new thread, and you can call `join()` on it. If the other thread is still working, `join()` makes the caller wait until the work ends, then reports the closure's return value in a `Result`, or reports that the thread stopped early because of a panic.

---

## Hand off the data to check

A new thread may live longer than the block that created it. If a closure only borrowed a list inside that block, the list might be dropped first. Use `move` so the closure takes over the `Vec`, and the new thread uses its own list. Remember Lesson 09: once the original variable hands off the list, it can't use it anymore.

Below, small lists stand in for two assets, and each element stands for the size of one piece. Both `spawn` calls run, and only then do we use `join` to collect the results. `expect` shows which check stopped if something goes wrong. Press **Ctrl+R** to see the two reports.

```rust
use std::thread;

fn main() {
    let scenery = vec![4, 6];
    let look = vec![2, 3, 1];

    let scenery_job = thread::spawn(move || scenery.iter().sum::<usize>());
    let look_job = thread::spawn(move || look.iter().sum::<usize>());

    let scenery_size = scenery_job.join().expect("backdrop check stopped");
    let look_size = look_job.join().expect("look check stopped");
    println!("Hot-spring backdrop: {scenery_size} units");
    println!("Orange-Lamp Sugarcane Sword look: {look_size} units");
}
```

> ⚠️ Intuition trap
>
> A job that starts first might finish last. Here the output always shows the backdrop first because only the main thread prints, and it prints after collecting both results. Calling `join()` in the middle of a game update can also make the screen wait until the job ends.

---

## Try it yourself

Finish `check_sizes`. Use two `thread::spawn` calls to add up the backdrop list and the look list separately, handing each list to its closure. Once both jobs have started, use `join()` to collect the results, then return a pair of sizes in the order "backdrop, look". An empty list adds up to 0. Press **Ctrl+R** to check.

```exercise
use std::thread;

fn check_sizes(scenery: Vec<usize>, look: Vec<usize>) -> (usize, usize) {
    todo!()
}
```

```check
fn main() {
    assert_eq!(check_sizes(vec![4, 6], vec![2, 3, 1]), (10, 6));
    assert_eq!(check_sizes(vec![], vec![9]), (0, 9));
    assert_eq!(check_sizes(vec![8, 5], vec![]), (13, 0));
}
```

```solution
use std::thread;

fn check_sizes(scenery: Vec<usize>, look: Vec<usize>) -> (usize, usize) {
    let scenery_job = thread::spawn(move || scenery.iter().sum::<usize>());
    let look_job = thread::spawn(move || look.iter().sum::<usize>());
    (scenery_job.join().unwrap(), look_job.join().unwrap())
}
```

In your own Cargo project, put the check into the module that loads assets. Have the job return the size or "asset missing" in a `Result`, then use `cargo test` to feed it one asset that exists and one that doesn't. Here a successful `join()` only means the thread ended normally. The `Result` the closure hands back is what says whether the check succeeded.
