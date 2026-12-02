## Write the waiting steps as one piece of work

Capybara wants to see the Hot-Spring Stage's list. Getting the list may take a wait, but the achievement screen can update while we wait. Lesson 58 tried to receive messages through a channel. This lesson lets the work itself say "not ready yet this time".

Put `async` in front of `fn`, and calling the function first hands back a value that implements **`Future`**, which stands for a piece of work that can be pushed along. At that point none of the function's steps have started. The program that schedules and pushes this work is called an **executor**.

The executor calls `poll` to let the work move forward a bit. The work says it's done with `Poll::Ready(result)`, or says it isn't done yet with `Poll::Pending`. While being pushed, the work can get a tool for notifying the executor, called a `Waker`. For example, when data arrives, it tells the executor that this work can try again.

---

## At .await, ask whether the result is ready

Writing `work.await` inside an `async` function pushes that work along. If it's already done, the result comes out and we carry on. If it reports `Pending`, the current work pauses too and hands the chance to run back to the executor. The next time it's pushed, it picks up from where it waited.

> ⚠️ Intuition trap
>
> `async` doesn't start a thread by itself. If a piece of work crunches a big batch of pictures in a row and never hands back the chance to run, other work on the same thread has to wait until it finishes. Waiting that can give up the chance to run and computing that keeps the processor busy need different arrangements.

---

## Push the Hot-Spring Stage list by hand

Here a `Cell` holds a ready flag. It lets code on the same thread read with `get()` and change the value with `set()`, even when a shared reference is held elsewhere. The standard library's `poll_fn` wraps a closure that says "what to do on each poll" into a `Future`.

`Box::pin` puts the work in a box and fixes its position, so it stays in place whenever it pauses and resumes. Use `as_mut()` to get a borrow that can push it. The `Context` passed when polling provides the notifying tool. This demo uses `Waker::noop()`, which never sends a notification, and the main program pushes once more by hand when the data is ready.

Press **Ctrl+R** and see which line prints before we enter `load_list`, and what the main program does while the work isn't finished.

```rust
use std::cell::Cell;
use std::future::{Future, poll_fn};
use std::task::{Context, Poll, Waker};

async fn load_list(ready: &Cell<bool>) -> &'static str {
    println!("Start loading");
    poll_fn(|_| {
        if ready.get() {
            Poll::Ready("Hot-Spring Stage list")
        } else {
            Poll::Pending
        }
    }).await
}

fn main() {
    let ready = Cell::new(false);
    let mut work = Box::pin(load_list(&ready));
    let mut context = Context::from_waker(Waker::noop());
    println!("Work created");
    assert_eq!(work.as_mut().poll(&mut context), Poll::Pending);

    println!("Updating the achievement screen while waiting");
    ready.set(true);
    assert_eq!(
        work.as_mut().poll(&mut context),
        Poll::Ready("Hot-Spring Stage list"),
    );
    println!("List received");
}
```

The example above uses two explicit polls to show pausing and resuming. On a real executor, work that returns `Pending` has to be able to send a notification when it makes progress, and the executor uses that to schedule a retry. This standard-library-only demo has the main program decide when to retry.

---

## Try it yourself

Finish `show_achievement`. When it runs, add one to the shared count, then return the achievement name that was passed in. Keep the `async` in front of the function. The check first creates two pieces of work and confirms the count hasn't gone up before polling, then pushes each one. These two short jobs don't wait for any data, so the first poll finishes them. Press **Ctrl+R** to check.

```exercise
use std::cell::Cell;

async fn show_achievement<'a>(shown: &Cell<u32>, name: &'a str) -> &'a str {
    todo!()
}
```

```check
use std::future::Future;
use std::task::{Context, Poll, Waker};

fn main() {
    let shown = Cell::new(4);
    let mut first = Box::pin(show_achievement(&shown, "First Soak"));
    let mut second = Box::pin(show_achievement(&shown, "Orange-Hat Stroll"));
    let mut context = Context::from_waker(Waker::noop());

    assert_eq!(shown.get(), 4);
    assert_eq!(second.as_mut().poll(&mut context), Poll::Ready("Orange-Hat Stroll"));
    assert_eq!(shown.get(), 5);
    assert_eq!(first.as_mut().poll(&mut context), Poll::Ready("First Soak"));
    assert_eq!(shown.get(), 6);
}
```

```solution
use std::cell::Cell;

async fn show_achievement<'a>(shown: &Cell<u32>, name: &'a str) -> &'a str {
    shown.set(shown.get() + 1);
    name
}
```

In your own Cargo project, add the previous page's `load_list`. Create two list jobs and have their flags turn `true` one after the other. Verify that while one is still waiting, the other can finish.
