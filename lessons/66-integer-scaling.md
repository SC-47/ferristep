## 先畫一張固定大小的小圖

把畫面切成一格一格，單格叫作**像素**。我們先做一張 8 × 8 像素的卡比巴拉小圖。程式用一個字元代表一格，`O` 是頭上的橘子，`B` 是棕色身體，`K` 是深色眼睛或腳，句點是透明。把這份圖片交給繪圖系統使用後，它就是一張**紋理**，可以用 `draw_texture` 畫到不同位置。

畫面也先做成固定的 160 × 90 像素，這組寬高叫作**遊戲解析度**。角色在關卡裡的位置叫作**世界座標**。**相機**決定畫面要看世界的哪一塊。角色往右走時，相機的左邊界跟著往右，原本在左邊的草地就滑出畫面，這就是橫向捲動。

---

## 用能放進視窗的最大整數倍率

把視窗寬、高各除以遊戲的寬、高，用整數除法拿掉小數，再取較小的結果。320 × 270 的視窗，寬最多放 2 倍，高最多放 3 倍，所以用 2 倍。放大的畫面是 320 × 180，多出的 90 像素放到上、下各 45。若多出奇數，右邊或下邊會多留 1 像素。

> ⚠️ 直覺陷阱
>
> 寬、高各用不同的倍率填滿視窗，圓圓的橘子就會被拉長。把每個像素放成 2.5 格寬時，有些像素會佔 2 格、有些佔 3 格。整數倍率讓每一格都用一樣大小的方塊表示。

**最近鄰取樣**是從小圖找最近的那一格顏色，直接拿來用。程式把角色小圖和整張遊戲畫面都設成最近鄰。視窗太小而放不下 1 倍時，遊戲提示放大視窗並暫停移動。

---

## 先畫世界，再把整張畫面放大

`render_target` 建一塊可以先畫圖、稍後再拿去顯示的畫布。設定有這塊畫布的相機後，繪圖指令都畫進小畫布。`set_default_camera()` 把後續指令切回視窗，最後才把小畫布放大貼上。`flip_y` 把畫布的上下方向轉回視窗的方向。

在視窗裡用左右鍵走動，再拉寬或拉高視窗，看看留邊怎麼變。也可以縮小到放不下遊戲的尺寸，再放大回來。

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

`.clamp(小, 大)` 把數值限制在兩個邊界之間，所以相機最多移到關卡右端。`dest_size` 指定貼到視窗上的成品寬高。`WHITE` 當作貼圖顏色時會保留原圖的顏色。

---

## 自己試試

補上 `scale.rs` 的 `fit`。遊戲的寬高都大於 0。回傳 `Some((倍率, 左邊留幾格, 上邊留幾格))`。如果寬或高任何一邊放不下 1 倍，回傳 `None`。視窗範例直接用這三個值決定貼圖的大小和位置。按 **Ctrl+R** 檢查。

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
