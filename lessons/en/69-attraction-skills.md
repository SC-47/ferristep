## Magnetism gets weaker with distance

Capybara learns "Soak Magnet", which pulls metal items toward itself. Look only left and right at first: subtract the item's position from the source's position. A positive difference means go right, and a negative one means go left. The difference's absolute value `abs()` is the distance between the two.

This move's pull is worked out as "range minus distance", multiplied by the skill's strength, then limited with `clamp` to between 0 and a per-step cap. The closer it is, the stronger the pull, until it hits the cap. Here the pull directly gives how many units to move each step, and finally we take the smaller of that and the remaining distance so the item doesn't overshoot the source.

| Situation | Soak Magnet's result |
| --- | --- |
| Skill learned, metal within range | Moves toward Capybara |
| Exactly at the edge of the range | Pull is 0 |
| Item overlaps the source | Stays where it is |
| Item is wood | The magnet doesn't take effect |

> ⚠️ Intuition trap
>
> Being close only passes the distance check. You also have to look at the kind of item and whether the character has learned the move. When they overlap, the distance is 0 and there's no direction to use, so return 0 first before working out the move.

---

## Light can pull from diagonally above

"Orange Glow Beckon" makes objects that can catch light move toward the light source. Subtract the object from the source to get the horizontal and vertical differences. A **vector** is a group of numbers that together express direction and size, and here it's these two differences. The straight-line distance from the object to the light is `(dx * dx + dy * dy).sqrt()`, where `sqrt()` takes the square root.

When the distance is greater than 0, divide each of the two differences by the distance to get a direction of length 1. Then multiply the direction by the per-step pull to work out how many units to move toward the light. The position updates once per fixed step, still following Lesson 64's approach.

When both moves are on, each one works out its move from **the same position at the start of this step**, then you add the horizontal parts together and the vertical parts together. Each move can also be strengthened separately, and Capybara's weapon, the Orange Dart, and gear, the Hot-Spring Towel Cape, can still be chosen independently.

---

## Try both attractions by the hot spring

Move Capybara with the left and right keys, M toggles Soak Magnet, L toggles Orange Glow Beckon, and R replays the items. The yellow dot is the light source, the small blue bead can catch light, the gray iron piece is metal, the orange iron piece takes both effects, and the brown wood piece stays in place. Bring Capybara near the orange iron piece, then turn on the orange glow, and watch how it walks when pulled in two directions at once.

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

`Vec2` is the vector macroquad uses to hold two numbers. `length()` is the straight-line distance worked out earlier. When both sources are very close, each move limits its own displacement, and the two may cancel each other out.

---

## Try it yourself

Fill in three functions. Each move shares the same distance rule. Strength and range are both greater than or equal to 0. Press **Ctrl+R** to check.

1. `step_size`: return 0 when overlapping or when the distance reaches the edge of the range. Otherwise use "range minus distance" times strength, limit it to between 0 and 3, then take the smaller of that and the remaining distance.
2. `magnet_step`: only metal moves. A positive displacement goes right and a negative one goes left. `signum()` gives the positive or negative direction, and `step_size` handles the size of the move.
3. `combined_step`: use the same item position to work out the magnet and the light. When `sensitive` is true and the distance is greater than 0, the light moves the item toward the source. Here both moves use range 10, and each strength comes from a parameter. Add the two moves' displacements and return `(horizontal, vertical)`.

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
