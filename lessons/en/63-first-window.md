## Part 8 | Pick a path for your project

You can take the game path and make a playable side-scroller, or take the data-analysis path and make an analysis that can be rerun with the same data. If you want to do both, build the game first, keep your test records, and then bring them to the data path for analysis.

This is the game path. This lesson should let you open a window, point to which line hands over the picture, and say which number increases when the character moves right or down. First recall Lesson 43's adding packages with Cargo, Lesson 60's `.await`, and the update flow that keeps repeating in Lesson 61.

macroquad is a package that opens windows, reads input, and draws pictures for Rust programs. Pressing "Run" in Ferris Step opens a separate game window. The first download of the package may need the internet. You can close the game window, or switch back to Ferris Step and press "Stop" at the top. Outside Ferris Step, put the example's files into the same Cargo project by path, then run `cargo run` in the project folder. The later game examples use this method too. The game path aims to let the same rules work on Linux, macOS, and Windows, and Ferris Step itself runs on Linux.

---

## Each frame, update first, then draw

One complete picture shown on the screen is called a **frame**. In one round of the loop, first change the character's position, then clear what the last picture drew and draw again, and finally hand over this frame with `next_frame().await` and carry on from there on the next frame.

The top-left corner of the screen is `(0, 0)`. Going right, the horizontal coordinate `x` increases. Going down, the vertical coordinate `y` increases. `draw_rectangle(x, y, width, height, color)` draws a rectangle from the given top-left corner.

> ⚠️ Intuition trap
>
> Calling `draw_rectangle` once only draws on this one frame. To make Capybara move, the next round has to change the position again and draw once more at the new position. When walking up, decrease `y`.

Switch to `src/main.rs` in the file menu. `use macroquad::prelude::*` brings in the common drawing functions and colors. `#[macroquad::main(...)]` tells the package to open a window with the given title and to drive the `async fn main` below it.

```cargo window
// file: Cargo.toml
[package]
name = "ferris_first_window"
version = "0.1.0"
edition = "2021"

[dependencies]
macroquad = "=0.4.16"
// file: src/main.rs
use macroquad::prelude::*;
mod position;
use position::next_position;

#[macroquad::main("Capybara Hot Spring")]
async fn main() {
    let mut position = (20.0, 60.0);
    println!("Hot spring window opened.");
    loop {
        position = next_position(position, (1.0, 0.0));
        let right_edge = (screen_width() - 24.0).max(0.0);
        if position.0 > right_edge {
            position.0 = 0.0;
        }

        clear_background(SKYBLUE);
        draw_rectangle(0.0, 78.0, screen_width(), 12.0, DARKGREEN);
        draw_rectangle(position.0, position.1, 24.0, 18.0, BROWN);
        draw_circle(position.0 + 16.0, position.1, 4.0, ORANGE);
        next_frame().await;
    }
}
// file: src/position.rs
pub fn next_position((x, y): (f32, f32), (dx, dy): (f32, f32)) -> (f32, f32) {
    (x + dx, y + dy)
}
```

The orange follows the block to the right, and starts over from the left after it reaches the edge of the window. `screen_width()` reads the window's current width, and `.max(0.0)` takes the larger of the two numbers, so the right edge is at least 0. Try widening the window and see how the floor and the moment it returns to the left each change. The next lesson will adjust the "one step per frame drawn" approach.

---

## Try it yourself

Fill in the example `position.rs`'s position function. Put the current `(x, y)` in the first pair of numbers, and this round's change `(dx, dy)` in the second pair. For example, `(20.0, 60.0)` moving left 3 and up 5 gives the next position `(17.0, 55.0)`. This function only calculates coordinates, and the rule for returning to the left stays in the game loop. Press **Ctrl+R** to check.

```exercise
fn next_position((x, y): (f32, f32), (dx, dy): (f32, f32)) -> (f32, f32) {
    todo!()
}
```

```check
fn main() {
    assert_eq!(next_position((20.0, 60.0), (1.0, 0.0)), (21.0, 60.0));
    assert_eq!(next_position((20.0, 60.0), (-3.0, -5.0)), (17.0, 55.0));
    assert_eq!(next_position((0.0, 0.0), (0.0, 3.0)), (0.0, 3.0));
    assert_eq!(next_position((0.0, 0.0), (-1.0, 0.0)), (-1.0, 0.0));
}
```

```solution
fn next_position((x, y): (f32, f32), (dx, dy): (f32, f32)) -> (f32, f32) {
    (x + dx, y + dy)
}
```
