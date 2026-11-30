## 磁力隨距離變弱

卡比巴拉學會「泡湯磁吸」，可以把金屬道具往自己拉。先只看左右，將來源的位置減掉道具的位置。差值是正數就往右，負數就往左。差值的絕對值 `abs()` 是兩者的距離。

這一招的拉力用「範圍減距離」算，乘上技能強度，再用 `clamp` 限在 0 到單步上限之間。愈靠近，拉得愈強，直到碰到上限。這裡用拉力直接算每一步要移動幾格，最後再和剩餘距離取較小值，避免越過來源。

| 情況 | 泡湯磁吸的結果 |
| --- | --- |
| 有學技能，金屬在範圍內 | 往卡比巴拉移動 |
| 剛好到範圍邊界 | 拉力是 0 |
| 道具與來源重疊 | 留在原位 |
| 道具是木頭 | 磁力不生效 |

> ⚠️ 直覺陷阱
>
> 靠得近只通過了距離檢查，還要看道具的種類和角色有沒有學這一招。重疊時距離是 0，也沒有可用的方向，應先回傳 0 再算位移。

---

## 光線可以從斜上方拉

「橘光招手」會讓可受光的物件往光源移動。把來源減掉物件，得到水平和垂直的差值。**向量**是一組可一起表示方向和大小的數字，此處就是這兩個差值。從物件到光源的直線距離是 `(dx * dx + dy * dy).sqrt()`，其中 `sqrt()` 是開平方根。

距離大於 0 時，把兩個差值各除以距離，得到長度為 1 的方向。再把方向乘上單步拉力，就能算出朝光源走幾格。位置每個固定步更新一次，仍沿用第 64 課的做法。

兩招同時開啟時，各自用**這一步開始時的同一個位置**算位移，再將水平分量相加、垂直分量相加。兩招也可以各自加強，卡比巴拉的武器「橘之鏢」和裝備「溫泉毛巾披風」仍可獨立選擇。

---

## 到溫泉邊試兩種吸引

左右鍵移動卡比巴拉，M 開關泡湯磁吸，L 開關橘光招手，R 重放道具。黃色圓點是光源，藍色小珠可受光，灰色鐵片是金屬，橘色鐵片兩種效果都吃得到，棕色木片留在原位。讓卡比巴拉靠近橘色鐵片，再開啟橘光，觀察它在兩個方向同時受力時的走法。

```cargo window
// file: Cargo.toml
[package]
name = "ferris_hot_spring_attraction"
version = "0.1.0"
edition = "2021"

[dependencies]
macroquad = "=0.4.16"
// file: src/main.rs
use macroquad::prelude::*;

mod attraction;
use attraction::{Effects, pull};

const LAMP: Vec2 = Vec2::new(370.0, 110.0);

struct Item {
    position: Vec2,
    metal: bool,
    light_sensitive: bool,
    color: Color,
}

fn starting_items() -> [Item; 4] {
    [
        Item { position: vec2(160.0, 215.0), metal: true, light_sensitive: false, color: GRAY },
        Item { position: vec2(320.0, 190.0), metal: false, light_sensitive: true, color: BLUE },
        Item { position: vec2(300.0, 236.0), metal: true, light_sensitive: true, color: ORANGE },
        Item { position: vec2(240.0, 225.0), metal: false, light_sensitive: false, color: DARKBROWN },
    ]
}

fn update_items(items: &mut [Item], hero: Vec2, effects: &Effects) {
    for item in items {
        let position = item.position;
        let magnetic = if item.metal {
            pull(position, hero, 160.0, effects.magnet)
        } else {
            Vec2::ZERO
        };
        let light = if item.light_sensitive {
            pull(position, LAMP, 160.0, effects.light)
        } else {
            Vec2::ZERO
        };
        item.position += magnetic + light;
    }
}

fn window() -> Conf {
    Conf {
        window_title: "Capybara Hot Spring Attraction".to_owned(),
        window_width: 560,
        window_height: 320,
        ..Default::default()
    }
}

#[macroquad::main(window)]
async fn main() {
    let mut items = starting_items();
    let mut hero = vec2(90.0, 255.0);
    let (mut magnet, mut light) = (false, false);
    let mut spare = 0;
    loop {
        if is_key_pressed(KeyCode::M) { magnet = !magnet; }
        if is_key_pressed(KeyCode::L) { light = !light; }
        if is_key_pressed(KeyCode::R) { items = starting_items(); }
        let direction = is_key_down(KeyCode::Right) as i32
            - is_key_down(KeyCode::Left) as i32;
        let effects = Effects {
            magnet: if magnet { 0.04 } else { 0.0 },
            light: if light { 0.03 } else { 0.0 },
        };
        let elapsed = (get_frame_time() * 1_000_000.0).round() as u64;
        spare += elapsed.min(100_000);
        while spare >= 10_000 {
            spare -= 10_000;
            hero.x = (hero.x + direction as f32 * 2.0).clamp(16.0, 544.0);
            update_items(&mut items, hero, &effects);
        }
        clear_background(SKYBLUE);
        draw_rectangle(0.0, 270.0, 560.0, 50.0, DARKGREEN);
        if light {
            draw_circle_lines(LAMP.x, LAMP.y, 160.0, 2.0, GOLD);
        }
        if magnet {
            draw_circle_lines(hero.x, hero.y, 160.0, 2.0, PURPLE);
        }
        draw_circle(LAMP.x, LAMP.y, 12.0, YELLOW);
        draw_rectangle(hero.x - 12.0, hero.y - 4.0, 24.0, 19.0, BROWN);
        draw_circle(hero.x + 4.0, hero.y - 6.0, 5.0, ORANGE);
        for item in &items {
            draw_circle(item.position.x, item.position.y, 6.0, item.color);
        }
        draw_text("Arrows: Move   M: Magnet   L: Light   R: Reset", 12.0, 28.0, 22.0, BLACK);
        next_frame().await;
    }
}
// file: src/attraction.rs
use macroquad::prelude::*;

pub struct Effects {
    pub magnet: f32,
    pub light: f32,
}

pub fn pull(item: Vec2, source: Vec2, range: f32, strength: f32) -> Vec2 {
    let offset = source - item;
    let distance = offset.length();
    if distance == 0.0 || distance >= range {
        return Vec2::ZERO;
    }
    let step = ((range - distance) * strength).clamp(0.0, 3.0).min(distance);
    offset / distance * step
}
```

`Vec2` 是 macroquad 用兩個數字表示的向量。`length()` 就是前面算的直線距離。當兩個來源都靠得很近時，每一招都限制自己的位移，而且可能互相抵消。

---

## 自己試試

補上三個函式。每招共用同一個距離規則。強度和範圍都大於或等於 0。按 **Ctrl+R** 檢查。

1. `step_size`：重疊或距離到達範圍邊界時回傳 0。其餘用「範圍減距離」乘強度，限制在 0 到 3 之間，再與剩餘距離取較小值。
2. `magnet_step`：只有金屬會動。正位移往右，負位移往左。`signum()` 可取得正負方向，位移大小交給 `step_size`。
3. `combined_step`：用同一個物件位置算磁力與光線。光線在 `sensitive` 是 true 且距離大於 0 時，沿著來源方向移動。這裡兩招都用範圍 10，強度各由參數提供。將兩招的位移相加，回傳 `(水平, 垂直)`。

```exercise
fn step_size(distance: f32, range: f32, strength: f32) -> f32 {
    todo!()
}

fn magnet_step(offset: f32, metal: bool, strength: f32) -> f32 {
    todo!()
}

fn combined_step(
    metal: bool, sensitive: bool, magnet_x: f32, light: (f32, f32),
    strengths: (f32, f32),
) -> (f32, f32) {
    todo!()
}
```

```check
fn near(actual: f32, expected: f32) {
    assert!((actual - expected).abs() < 0.0001, "{actual} != {expected}");
}

fn main() {
    assert_eq!(step_size(10.0, 10.0, 1.0), 0.0);
    assert_eq!(step_size(11.0, 10.0, 1.0), 0.0);
    assert_eq!(step_size(0.0, 10.0, 1.0), 0.0);
    assert_eq!(step_size(1.0, 10.0, 1.0), 1.0);
    assert_eq!(step_size(5.0, 10.0, 1.0), 3.0);
    near(step_size(9.0, 10.0, 0.5), 0.5);
    assert_eq!(magnet_step(-4.0, true, 1.0), -3.0);
    assert_eq!(magnet_step(4.0, false, 1.0), 0.0);
    assert_eq!(magnet_step(0.0, true, 1.0), 0.0);
    assert_eq!(combined_step(true, true, 4.0, (0.0, 0.0), (1.0, 1.0)), (3.0, 0.0));
    assert_eq!(combined_step(true, true, 4.0, (3.0, 4.0), (0.0, 0.0)), (0.0, 0.0));
    assert_eq!(combined_step(false, true, 4.0, (0.0, 10.0), (1.0, 1.0)), (0.0, 0.0));
    assert_eq!(combined_step(false, false, 4.0, (3.0, 4.0), (1.0, 1.0)), (0.0, 0.0));
    let (x, y) = combined_step(true, true, -4.0, (3.0, 4.0), (1.0, 0.4));
    near(x, -1.8);
    near(y, 1.6);
}
```

```solution
fn step_size(distance: f32, range: f32, strength: f32) -> f32 {
    if distance == 0.0 || distance >= range {
        return 0.0;
    }
    ((range - distance) * strength).clamp(0.0, 3.0).min(distance)
}

fn magnet_step(offset: f32, metal: bool, strength: f32) -> f32 {
    if !metal {
        return 0.0;
    }
    offset.signum() * step_size(offset.abs(), 10.0, strength)
}

fn combined_step(
    metal: bool, sensitive: bool, magnet_x: f32, light: (f32, f32),
    strengths: (f32, f32),
) -> (f32, f32) {
    let magnet = magnet_step(magnet_x, metal, strengths.0);
    let (dx, dy) = light;
    let distance = (dx * dx + dy * dy).sqrt();
    if !sensitive || distance == 0.0 {
        return (magnet, 0.0);
    }
    let step = step_size(distance, 10.0, strengths.1);
    (magnet + dx / distance * step, dy / distance * step)
}
```
