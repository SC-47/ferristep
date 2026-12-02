## Two jobs each add one, so why is the count short?

Two loading jobs both want to update the same finished-count. Break "add one" apart and it is: read the old value, work out the new value, write it back. Suppose the count starts at 0, and picture two threads interleaving with no protection at all.

| Step | A | B | Count |
| --- | --- | --- | --- |
| 1 | Reads 0 | | 0 |
| 2 | | Reads 0 | 0 |
| 3 | Writes 1 | | 1 |
| 4 | | Writes 1 | 1 |

When different threads access the same memory, at least one of the accesses is a write, and the program doesn't arrange for the conflicting accesses to happen one after another, you have a **data race**. The table explains the conflict with one missed count, but a program that really has a data race has no result you can rely on. The borrowing rules from Lesson 10 refuse to let two borrows mutate the same data at once.

---

## Expected compile failure: two threads both want to borrow mutably

`thread::scope` waits for the threads started inside its block to end before it leaves the block. Starting jobs with `scope.spawn` lets them borrow outside variables. The two jobs can still interleave, and the borrowing rules still apply.

Each thread gets one of two borrows. Press **Ctrl+R** to see the guide, then find the original diagnostic `E0499`. Start from `first`'s first mutable borrow and read down: the first closure still needs it, yet `second` already wants to borrow the same data mutably.

```should_fail
use std::thread;

fn main() {
    let mut loaded = 0;
    let first = &mut loaded;
    let second = &mut loaded;
    thread::scope(|scope| {
        scope.spawn(|| *first += 1);
        scope.spawn(|| *second += 1);
    });
}
```

> ⚠️ Intuition trap
>
> Even writing the two borrows one after the other can make their live ranges overlap. The first borrow is kept for the first thread, so the second has to wait until it's done. To add twice safely, you can use the lock on the next page to take the changes one at a time.

---

## Share one count and take turns changing it

Lesson 51 used traits to describe what abilities a type has. Rust uses `Send` to say a value can safely move to another thread, and `Sync` to say its shared reference `&T` can safely be passed to another thread. A `String`, for example, can be handed to a background job, while Lesson 54's `Rc` can only be shared within one thread, because its keeper count has no protection across threads.

`Arc` is a smart pointer that lets several threads keep the same data together. Like `Rc`, `Arc::clone` adds one keeper that still points to the same value. To share a count that can be changed, add a `Mutex`. A **mutex** (mutual-exclusion lock) lets only one holder at a time use the value inside.

`lock()` waits until it gets the lock, then hands back a result. On success you get a value called a **lock guard**, and `*` reaches the count inside. When the guard is dropped, the lock is released. The example uses `expect` to report a problem if the lock's previous holder ended abnormally with a panic.

```rust
use std::sync::{Arc, Mutex};
use std::thread;

fn main() {
    let loaded = Arc::new(Mutex::new(0));
    let mut jobs = Vec::new();
    for _ in 0..2 {
        let counter = Arc::clone(&loaded);
        jobs.push(thread::spawn(move || {
            let mut count = counter.lock().expect("count lock failed");
            *count += 1;
        }));
    }
    for job in jobs {
        job.join().expect("loading job stopped");
    }
    println!("Finished {} assets", *loaded.lock().unwrap());
}
```

---

## While you hold a lock, do only what's needed

Both jobs hold the lock only while adding one. But if job A holds the backdrop list's lock while waiting for the look list's lock, and B happens to do the opposite, they may wait on each other forever. That's called a **deadlock**. When you need two locks, you can require every job to take them in the same order. Also release any lock a job might need before you call `join`.

This finished-count could also be kept by the main thread alone. Each time it receives a success message from Lesson 58's channel, the main thread adds one. With a single place that writes, the count itself doesn't need a shared lock.

---

## Try it yourself

Each cell stands for the loading result of one asset, and `true` means success. The starter code already starts one thread per cell and waits for all of them to end. In a successful job, take the shared count's lock and add one. On failure, skip it. At the end, return how many succeeded. Press **Ctrl+R** to check.

```exercise
use std::sync::{Arc, Mutex};
use std::thread;

fn count_loaded(results: Vec<bool>) -> usize {
    let loaded = Arc::new(Mutex::new(0));
    let mut jobs = Vec::new();
    for success in results {
        let counter = Arc::clone(&loaded);
        jobs.push(thread::spawn(move || {
            todo!()
        }));
    }
    for job in jobs {
        job.join().unwrap();
    }
    let total = *loaded.lock().unwrap();
    total
}
```

```check
fn main() {
    assert_eq!(count_loaded(vec![true, false, true, true]), 3);
    assert_eq!(count_loaded(vec![false, false]), 0);
    assert_eq!(count_loaded(vec![]), 0);
    assert_eq!(count_loaded(vec![true; 16]), 16);
}
```

```solution
use std::sync::{Arc, Mutex};
use std::thread;

fn count_loaded(results: Vec<bool>) -> usize {
    let loaded = Arc::new(Mutex::new(0));
    let mut jobs = Vec::new();
    for success in results {
        let counter = Arc::clone(&loaded);
        jobs.push(thread::spawn(move || {
            if success {
                let mut count = counter.lock().unwrap();
                *count += 1;
            }
        }));
    }
    for job in jobs {
        job.join().unwrap();
    }
    let total = *loaded.lock().unwrap();
    total
}
```

In your own Cargo project, once the loading jobs end, compare the shared count with the number of success messages. The test can supply whether each job succeeds, while the order the jobs finish in is up to the computer.
