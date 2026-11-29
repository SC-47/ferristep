## 用矩形表示角色和平台

角色的圖可以有耳朵和橘子，碰撞先用簡單的矩形。這個跟著角色移動、用來判斷碰撞的矩形叫**碰撞盒**。它的四邊分別平行於畫面的兩條座標軸，英文簡稱 **AABB**。用左上角和寬、高，可以算出右邊 `x + w` 和底邊 `y + h`。

一個固定步裡，先沿水平方向移，再沿垂直方向移。水平位移碰到牆，就把角色放到牆邊。往下移時碰到平台頂面，就讓角色底邊停在平台頂面。往上撞到平台底面，就把角色頂邊放到平台下方。平台在這課是實心的。沿用第 63 課的畫面座標，向下的速度為正，向上的速度為負。

> ⚠️ 直覺陷阱
>
> 貼著牆時，如果角色和平台在水平方向只有邊緣相接，兩者沒有共同的寬度，角色仍能往下掉。要判定落地，得同時有水平重疊和向下碰到頂面的動作。

---

## 從舊位置走到新位置時檢查邊界

假設角色的底邊原本在 38，這步打算移到 44，而平台頂面在 40。只要水平方向有重疊，這一步就穿過了 40。角色應停在 40 上方，哪怕這一步原本會越過整塊薄平台。若角色高度是 8，左上角的 `y` 就要改成 `40 - 8 = 32`。

**重力**在這裡就是每步為向下的速度加 1，最多到 6。落地會把垂直速度變成 0。下一步即使還沒按鍵，重力也會讓角色試著往下走 1 格，所以還站在平台上時會再次判定落地。跳躍只能從上一步的落地狀態出發，並把垂直速度設成負數。

| 這一步碰到 | 怎麼處理 | 算落地嗎 |
| --- | --- | --- |
| 側面牆壁 | 水平位移停在牆面 | 由接下來的垂直移動決定 |
| 頭頂的底面 | 垂直速度歸零 | 否 |
| 腳下的頂面 | 垂直速度歸零 | 是 |

---

## 在溫泉石板上跑跳

用左右鍵移動，按空白鍵跳上石板。試試從石板下面跳起、從側面貼近，再從石板邊緣走出去。碰撞函式在 `collision.rs`，會比較舊邊界和預計的新邊界，選出沿該方向最先遇到的面。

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

## 自己試試

補上 `collision.rs` 的 `move_y`。角色已做完水平移動，原本沒有卡在平台裡。每個矩形的寬高都大於 0。傳進來的 `dy` 是這一步想移動的格數。回傳 `(修正後的 y, 是否撞到一個面)`。剛好到達表面也算撞到，`dy == 0` 時維持原位並回傳 `false`。

先用給你的 `overlaps` 檢查水平重疊，再看上下哪個方向可能撞到。若路上有多個平台，應停在最先碰到的那個，不管它在清單裡排第幾個。遊戲知道這一步的 `dy`，能用你回傳的結果區分落地與撞頭。按 **Ctrl+R** 檢查。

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
