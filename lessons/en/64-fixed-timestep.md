## A fixed time step makes fast and slow machines walk equally far

Last lesson, Capybara took one step for every frame drawn. If one machine draws 60 frames a second and another draws 120, the character on the second one walks twice as far.

A **fixed time step** means every update stands for the same length of game time. Here each step stands for 10 milliseconds, and Capybara walks 1 unit per step. Each time a new frame is about to be drawn, first add the time that just passed to the "time not used up yet". This value that keeps the leftover is called an **accumulator**. Whenever it holds 10 milliseconds, take one step and subtract 10 milliseconds.

| This frame took | Plus the previous frame's leftover | Updates | Left for next frame |
| --- | --- | --- | --- |
| 7 ms | 7 ms | 0 | 7 ms |
| 18 ms | 25 ms | 2 | 5 ms |
| 5 ms | 10 ms | 1 | 0 ms |

> ⚠️ Intuition trap
>
> Drawing one frame can do zero, one, or several updates. If you throw away the leftover 7 ms, later updates undercount that 7 ms. The last row has just enough for one step, so the loop condition uses "greater than or equal to".

---

## Catch up with fixed steps first, then draw a frame

`get_frame_time()` returns the seconds the previous frame took. The program multiplies it by a million and rounds, turning seconds into whole microseconds. 1 millisecond is 1,000 microseconds, so the program uses 10,000 microseconds as one step. Using the same rule lets you compare different ways of splitting frames.

For a very long frame, such as 2 seconds reported all at once after a window pause, use `.min(...)` to take the smaller value, counting at most 100 milliseconds for a single frame. The excess time is dropped on purpose, so when the game is stuck, game time loses a stretch, but after it recovers it catches up by at most ten steps.

```cargo window
// file: Cargo.toml
[package]
name = "ferris_fixed_step"
version = "0.1.0"
edition = "2021"

[dependencies]
macroquad = "=0.4.16"
// file: src/main.rs
use macroquad::prelude::*;
mod clock;
use clock::count_steps;

#[macroquad::main("Capybara Fixed Steps")]
async fn main() {
    let mut spare = 0;
    let mut steps_walked = 0;
    loop {
        let elapsed = (get_frame_time() * 1_000_000.0).round() as u64;
        for _ in 0..count_steps(&mut spare, elapsed) {
            steps_walked += 1;
        }

        let lane_width = (screen_width() - 24.0).max(1.0);
        let x = steps_walked as f32 % lane_width;
        clear_background(SKYBLUE);
        draw_rectangle(0.0, 90.0, screen_width(), 12.0, DARKGREEN);
        draw_rectangle(x, 72.0, 24.0, 18.0, BROWN);
        draw_circle(x + 16.0, 72.0, 4.0, ORANGE);
        draw_text(&format!("Steps: {steps_walked}"), 12.0, 32.0, 24.0, BLACK);
        next_frame().await;
    }
}
// file: src/clock.rs
pub fn count_steps(spare: &mut u64, elapsed: u64) -> u64 {
    *spare += elapsed.min(100_000);
    let mut steps = 0;
    while *spare >= 10_000 {
        *spare -= 10_000;
        steps += 1;
    }
    steps
}
```

The step count on screen is the total of all updates. When the character reaches the right side of the screen, `%` uses the remainder to fold the drawn position back to the left. You can watch the step count on screens with different refresh rates: when things run smoothly it goes up by about 100 steps a second. On screen, some frames may stay in place, and some may jump two cells at once.

---

## Try it yourself

Finish `count_steps` in `clock.rs`. It keeps the leftover in a mutable reference and returns how many steps this frame can take. All inputs are in microseconds, and the leftover is below 10,000 when you enter the function. A single frame counts at most 100,000 microseconds, and time that's still not enough for a step after subtracting must be kept.

If each step walks 1 unit, the number of updates is also the number of units walked. Compare the position and leftover when a total of 37 milliseconds comes as one frame, or is split into 7, 18, and 12 milliseconds. Press **Ctrl+R** to check.

```exercise
fn count_steps(spare: &mut u64, elapsed: u64) -> u64 {
    todo!()
}
```

```check
fn walk(frames: &[u64]) -> (u64, u64) {
    let mut spare = 0;
    let mut position = 0;
    for &elapsed in frames {
        position += count_steps(&mut spare, elapsed);
    }
    (position, spare)
}

fn main() {
    assert_eq!(walk(&[7_000]), (0, 7_000));
    assert_eq!(walk(&[7_000, 18_000]), (2, 5_000));
    assert_eq!(walk(&[7_000, 18_000, 5_000]), (3, 0));
    assert_eq!(walk(&[37_000]), (3, 7_000));
    assert_eq!(walk(&[7_000, 18_000, 12_000]), (3, 7_000));
    assert_eq!(walk(&[4_000, 2_000_000]), (10, 4_000));
}
```

```solution
fn count_steps(spare: &mut u64, elapsed: u64) -> u64 {
    *spare += elapsed.min(100_000);
    let mut steps = 0;
    while *spare >= 10_000 {
        *spare -= 10_000;
        steps += 1;
    }
    steps
}
```
