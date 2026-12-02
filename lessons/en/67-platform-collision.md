## Use rectangles for the character and the platforms

The character's picture can have ears and an orange, but collisions start with simple rectangles. This rectangle that moves with the character and is used to decide collisions is called the **collision box**. Its four sides are parallel to the screen's two coordinate axes, and it's abbreviated **AABB** (axis-aligned bounding box). With the top-left corner plus the width and height, you can work out the right edge `x + w` and the bottom edge `y + h`.

Within one fixed step, move horizontally first, then vertically. If the horizontal move hits a wall, put the character next to the wall. If a downward move hits a platform's top surface, stop the character's bottom edge at that top surface. If an upward move bumps a platform's underside, put the character's top edge just below the platform. In this lesson platforms are solid. Following Lesson 63's screen coordinates, downward speed is positive and upward speed is negative.

> ⚠️ Intuition trap
>
> When pressed against a wall, if the character and the platform only touch at an edge horizontally, they share no width, and the character can still fall. To count as landing, you need both horizontal overlap and a downward move that hits the top surface.

---

## Check the boundary when going from the old position to the new one

Say the character's bottom edge was at 38, this step plans to move it to 44, and a platform's top surface is at 40. As long as there's horizontal overlap, this step passes through 40. The character should stop on top of 40, even if the step would have jumped clean over the whole thin platform. If the character's height is 8, the top-left `y` should become `40 - 8 = 32`.

**Gravity** here simply adds 1 to the downward speed each step, up to 6. Landing sets the vertical speed to 0. On the next step, even with no key pressed, gravity makes the character try to move down 1 unit, so while it's still standing on the platform, landing is decided again. A jump can only start from the previous step's landed state, and sets the vertical speed to a negative number.

| This step hits | How to handle it | Counts as landing? |
| --- | --- | --- |
| A wall at the side | The horizontal move stops at the wall face | Decided by the vertical move that follows |
| The underside overhead | Vertical speed goes to zero | No |
| The top surface under the feet | Vertical speed goes to zero | Yes |

---

## Run and jump on the hot-spring stones

Move with the left and right keys, and press the space bar to jump up onto the stone slabs. Try jumping from below a slab, getting close from the side, and then walking off the edge of a slab. The collision functions are in `collision.rs`. They compare the old bounds with the planned new bounds and pick the first surface met along that direction.

```cargo window
// file: Cargo.toml
[package]
name = "ferris_platforms"
version = "0.1.0"
edition = "2021"

[dependencies]
macroquad = "=0.4.16"
// file: src/main.rs
use macroquad::prelude::*;
mod collision;
use collision::{Box2, move_x, move_y};

const PLATFORMS: [Box2; 4] = [
    Box2 { x: 0, y: 300, w: 800, h: 45 },
    Box2 { x: 105, y: 274, w: 86, h: 8 },
    Box2 { x: 220, y: 249, w: 100, h: 8 },
    Box2 { x: 380, y: 250, w: 20, h: 50 },
];

#[macroquad::main("Capybara Hot Spring Stones")]
async fn main() {
    let mut body = Box2 { x: 30, y: 282, w: 24, h: 18 };
    let mut vy = 0;
    let mut grounded = true;
    let mut jump = false;
    let mut spare = 0;
    loop {
        let direction = is_key_down(KeyCode::Right) as i32 - is_key_down(KeyCode::Left) as i32;
        jump = jump || is_key_pressed(KeyCode::Space);
        let elapsed = (get_frame_time() * 1_000_000.0).round() as u64;
        spare += elapsed.min(100_000);
        while spare >= 10_000 {
            spare -= 10_000;
            if jump && grounded {
                vy = -10;
            }
            jump = false;
            vy = (vy + 1).min(6);
            body.x = move_x(body, direction * 2, &PLATFORMS).clamp(0, 776);
            let (y, hit) = move_y(body, vy, &PLATFORMS);
            body.y = y;
            grounded = hit && vy > 0;
            if hit {
                vy = 0;
            }
        }

        clear_background(SKYBLUE);
        for p in PLATFORMS {
            draw_rectangle(p.x as f32, p.y as f32, p.w as f32, p.h as f32, DARKGREEN);
        }
        draw_rectangle(body.x as f32, body.y as f32, body.w as f32, body.h as f32, BROWN);
        draw_circle(body.x as f32 + 16.0, body.y as f32, 4.0, ORANGE);
        draw_text("Arrows: Move   Space: Jump", 16.0, 30.0, 24.0, BLACK);
        next_frame().await;
    }
}
// file: src/collision.rs
#[derive(Clone, Copy)]
pub struct Box2 {
    pub x: i32,
    pub y: i32,
    pub w: i32,
    pub h: i32,
}

fn overlaps(a: i32, a_size: i32, b: i32, b_size: i32) -> bool {
    a < b + b_size && b < a + a_size
}

pub fn move_x(body: Box2, dx: i32, platforms: &[Box2]) -> i32 {
    let mut x = body.x + dx;
    for p in platforms {
        if overlaps(body.y, body.h, p.y, p.h) {
            if dx > 0 && body.x + body.w <= p.x {
                x = x.min(p.x - body.w);
            } else if dx < 0 && body.x >= p.x + p.w {
                x = x.max(p.x + p.w);
            }
        }
    }
    x
}

pub fn move_y(body: Box2, dy: i32, platforms: &[Box2]) -> (i32, bool) {
    let mut y = body.y + dy;
    let mut hit = false;
    for p in platforms {
        if !overlaps(body.x, body.w, p.x, p.w) {
            continue;
        }
        let top_limit = p.y - body.h;
        let bottom_limit = p.y + p.h;
        if dy > 0 && body.y <= top_limit && y >= top_limit {
            y = top_limit;
            hit = true;
        } else if dy < 0 && body.y >= bottom_limit && y <= bottom_limit {
            y = bottom_limit;
            hit = true;
        }
    }
    (y, hit)
}
```

---

## Try it yourself

Fill in `move_y` in `collision.rs`. The character has already finished its horizontal move and wasn't stuck inside a platform to begin with. Every rectangle's width and height are greater than 0. The `dy` passed in is the number of units this step wants to move. Return `(corrected y, whether a surface was hit)`. Landing exactly on a surface counts as a hit, and when `dy == 0`, keep the position and return `false`.

First use the `overlaps` you're given to check horizontal overlap, then see which direction, up or down, might hit. If several platforms are in the way, stop at the first one met, no matter where it sits in the list. The game knows this step's `dy`, so it can use your result to tell landing from bumping the head. Press **Ctrl+R** to check.

```exercise
#[derive(Clone, Copy)]
struct Box2 {
    x: i32,
    y: i32,
    w: i32,
    h: i32,
}

fn overlaps(a: i32, a_size: i32, b: i32, b_size: i32) -> bool {
    a < b + b_size && b < a + a_size
}

fn move_y(body: Box2, dy: i32, platforms: &[Box2]) -> (i32, bool) {
    todo!()
}
```

```check
fn main() {
    let stone = Box2 { x: 20, y: 40, w: 32, h: 3 };
    let lower = Box2 { y: 52, ..stone };
    let above = Box2 { x: 25, y: 30, w: 8, h: 8 };
    let below = Box2 { y: 45, ..above };
    let beside = Box2 { x: 12, ..above };
    assert_eq!(move_y(above, 6, &[stone]), (32, true));
    assert_eq!(move_y(above, 2, &[stone]), (32, true));
    assert_eq!(move_y(above, 1, &[stone]), (31, false));
    assert_eq!(move_y(beside, 6, &[stone]), (36, false));
    assert_eq!(move_y(below, -7, &[stone]), (43, true));
    assert_eq!(move_y(above, 0, &[stone]), (30, false));

    assert_eq!(move_y(above, 26, &[lower, stone]), (32, true));
    assert_eq!(move_y(above, 26, &[stone, lower]), (32, true));
    let under_both = Box2 { y: 60, ..above };
    assert_eq!(move_y(under_both, -24, &[stone, lower]), (55, true));
}
```

```solution
#[derive(Clone, Copy)]
struct Box2 {
    x: i32,
    y: i32,
    w: i32,
    h: i32,
}

fn overlaps(a: i32, a_size: i32, b: i32, b_size: i32) -> bool {
    a < b + b_size && b < a + a_size
}

fn move_y(body: Box2, dy: i32, platforms: &[Box2]) -> (i32, bool) {
    let mut y = body.y + dy;
    let mut hit = false;
    for p in platforms {
        if !overlaps(body.x, body.w, p.x, p.w) {
            continue;
        }
        let top_limit = p.y - body.h;
        let bottom_limit = p.y + p.h;
        if dy > 0 && body.y <= top_limit && y >= top_limit {
            y = top_limit;
            hit = true;
        } else if dy < 0 && body.y >= bottom_limit && y <= bottom_limit {
            y = bottom_limit;
            hit = true;
        }
    }
    (y, hit)
}
```
