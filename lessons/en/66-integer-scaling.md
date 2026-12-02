## First draw a small picture of a fixed size

Cut the screen into little cells, and a single cell is called a **pixel**. First we make an 8 × 8 pixel picture of Capybara. The program uses one character for one cell: `O` is the orange on the head, `B` is the brown body, `K` is the dark eyes or feet, and a period is transparent. Once this picture is handed to the drawing system, it becomes a **texture**, which `draw_texture` can draw at different positions.

The screen is also made a fixed 160 × 90 pixels first, and this width and height is called the **game resolution**. The character's position in the level is called the **world coordinate**. The **camera** decides which part of the world the screen looks at. When the character walks right, the camera's left edge moves right with it, and the grass that was on the left slides out of the screen. That's horizontal scrolling.

---

## Use the largest whole-number scale that fits in the window

Divide the window's width and height by the game's width and height, drop the fractions with integer division, and take the smaller result. In a 320 × 270 window, the width fits at most 2 times and the height at most 3 times, so use 2 times. The enlarged picture is 320 × 180, and the extra 90 pixels go 45 on the top and 45 on the bottom. If the extra is odd, the right or bottom side keeps 1 more pixel.

> ⚠️ Intuition trap
>
> If the width and the height use different scales to fill the window, the round orange gets stretched. When each pixel is placed 2.5 cells wide, some pixels take up 2 cells and some take up 3. A whole-number scale makes every cell use a block of the same size.

**Nearest-neighbor sampling** finds the closest cell's color in the small picture and uses it directly. The program sets both the character's small picture and the whole game screen to nearest-neighbor. When the window is too small to fit even 1 times, the game suggests enlarging the window and pauses movement.

---

## Draw the world first, then enlarge the whole screen

`render_target` creates a canvas you can draw on first and take to display later. After you set a camera with this canvas, the drawing commands all draw into the small canvas. `set_default_camera()` switches later commands back to the window, and only at the end is the small canvas enlarged and pasted on. `flip_y` turns the canvas's up-and-down direction back to the window's.

In the window, walk with the left and right keys, then widen or heighten the window and see how the margins change. You can also shrink it below a size that fits the game, then enlarge it back.

```cargo window
// file: Cargo.toml
[package]
name = "ferris_pixel_view"
version = "0.1.0"
edition = "2021"

[dependencies]
macroquad = "=0.4.16"
// file: src/main.rs
use macroquad::prelude::*;
mod scale;
use scale::fit;

const WIDTH: u32 = 160;
const HEIGHT: u32 = 90;

fn capybara_texture() -> Texture2D {
    let rows = [
        "....OO..", "....OO..", "..BBBB..", ".BBBBKB.",
        ".BBBBBBB", "BBBBBBBB", ".BBBBBB.", ".K....K.",
    ];
    let mut image = Image::gen_image_color(8, 8, BLANK);
    for (y, row) in rows.iter().enumerate() {
        for (x, pixel) in row.chars().enumerate() {
            let color = match pixel {
                'O' => ORANGE,
                'B' => BROWN,
                'K' => DARKBROWN,
                _ => BLANK,
            };
            image.set_pixel(x as u32, y as u32, color);
        }
    }
    let sprite = Texture2D::from_image(&image);
    sprite.set_filter(FilterMode::Nearest);
    sprite
}

#[macroquad::main("Capybara Pixel Trail")]
async fn main() {
    let sprite = capybara_texture();
    let canvas = render_target(WIDTH, HEIGHT);
    canvas.texture.set_filter(FilterMode::Nearest);
    let mut x = 16_i32;
    let mut spare = 0_u64;
    loop {
        let placement = fit(screen_width() as u32, screen_height() as u32, WIDTH, HEIGHT);
        if let Some((scale, left, top)) = placement {
            let elapsed = (get_frame_time() * 1_000_000.0).round() as u64;
            spare += elapsed.min(100_000);
            while spare >= 10_000 {
                spare -= 10_000;
                let right = is_key_down(KeyCode::Right) as i32;
                let left = is_key_down(KeyCode::Left) as i32;
                x = (x + right - left).clamp(0, 312);
            }

            let camera_x = (x - 76).clamp(0, 160);
            let view = Rect::new(camera_x as f32, 0.0, WIDTH as f32, HEIGHT as f32);
            set_camera(&Camera2D {
                render_target: Some(canvas.clone()),
                ..Camera2D::from_display_rect(view)
            });
            clear_background(SKYBLUE);
            draw_rectangle(0.0, 70.0, 320.0, 20.0, DARKGREEN);
            for stone in [32.0, 96.0, 152.0, 216.0, 284.0] {
                draw_rectangle(stone, 66.0, 12.0, 4.0, GRAY);
            }
            draw_texture(&sprite, x as f32, 62.0, WHITE);

            set_default_camera();
            clear_background(BLACK);
            draw_texture_ex(&canvas.texture, left as f32, top as f32, WHITE, DrawTextureParams {
                dest_size: Some(vec2((WIDTH * scale) as f32, (HEIGHT * scale) as f32)),
                flip_y: true,
                ..Default::default()
            });
        } else {
            clear_background(BLACK);
            draw_text("Resize", 4.0, 18.0, 16.0, WHITE);
        }
        next_frame().await;
    }
}
// file: src/scale.rs
pub fn fit(w: u32, h: u32, game_w: u32, game_h: u32) -> Option<(u32, u32, u32)> {
    let scale = (w / game_w).min(h / game_h);
    if scale == 0 {
        return None;
    }
    Some((scale, (w - game_w * scale) / 2, (h - game_h * scale) / 2))
}
```

`.clamp(min, max)` limits a number to between two bounds, so the camera can move at most to the right end of the level. `dest_size` sets the width and height of the finished image pasted onto the window. When `WHITE` is used as the texture color, the original picture's colors are kept.

---

## Try it yourself

Fill in `fit` in `scale.rs`. The game's width and height are both greater than 0. Return `Some((scale, left margin, top margin))`. If either the width or the height can't fit 1 times, return `None`. The window example uses these three values directly to decide the picture's size and position. Press **Ctrl+R** to check.

```exercise
fn fit(w: u32, h: u32, game_w: u32, game_h: u32) -> Option<(u32, u32, u32)> {
    todo!()
}
```

```check
fn main() {
    assert_eq!(fit(160, 90, 160, 90), Some((1, 0, 0)));
    assert_eq!(fit(320, 270, 160, 90), Some((2, 0, 45)));
    assert_eq!(fit(641, 271, 160, 90), Some((3, 80, 0)));
    assert_eq!(fit(321, 184, 160, 90), Some((2, 0, 2)));
    assert_eq!(fit(159, 900, 160, 90), None);
    assert_eq!(fit(900, 89, 160, 90), None);
    assert_eq!(fit(18, 12, 3, 4), Some((3, 4, 0)));
}
```

```solution
fn fit(w: u32, h: u32, game_w: u32, game_h: u32) -> Option<(u32, u32, u32)> {
    let scale = (w / game_w).min(h / game_h);
    if scale == 0 {
        return None;
    }
    Some((scale, (w - game_w * scale) / 2, (h - game_h * scale) / 2))
}
```
