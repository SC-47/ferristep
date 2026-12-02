## 用狀態機處理死亡與重生

第 15 課用列舉表示角色的狀態。**狀態機**再加上切換規則，依目前狀態決定如何回應**事件**。碰到陷阱或走完一個固定步，都可以是事件。

| 目前狀態 | 收到的事件 | 接下來做什麼 |
| --- | --- | --- |
| 站立或在空中 | 移動後回報有沒有落地 | 落地就站立，否則在空中 |
| 站立或在空中 | 啟用重生點 | 記下位置，狀態照舊 |
| 站立或在空中 | 碰到致命陷阱 | 記一次死亡，開始倒數 |
| 死亡 | 經過一個固定步 | 倒數減一，數完便回到重生點 |
| 重生中 | 經過一個固定步 | 回到站立，下個固定步可操作 |

> ⚠️ 直覺陷阱
>
> 一幀可以補做多個固定步，角色也可能還留在陷阱上。只讓活著的角色接收致命事件，死亡數才只加一次。倒數跟著固定步走，畫了幾張圖都不會改變還要等多久。

---

## 在兩座溫泉旗之間試跑

左邊的旗一開始已生效。用左右鍵踩著地面走進紅色陷阱，等 60 步後會回到左旗。再試著用空白鍵跳過陷阱，走到右旗附近按 E，讓第二座變綠。回頭踩進陷阱，這次會回到右旗。旗子都立在平地，回去時腳下有地面。

切到「重生中」時把位置移回角色記下的重生點，補滿血量，水平和垂直速度都歸零。溫泉毛巾披風和已學的橘子翻身技能留在原本的欄位。

在檔案選單切到 `life.rs` 看事件怎麼進到 `advance_life`。遊戲每個固定步先看角色能不能行動。若正在倒數或重生，只交出 `Tick`。能行動時才更新位置、檢查陷阱和接收啟用旗子的動作。同一步若碰到陷阱，優先處理死亡。步長沿用 10 毫秒，死亡倒數 60 步就是 600 毫秒。

```cargo window
// file: Cargo.toml
[package]
name = "ferris_respawn"
version = "0.1.0"
edition = "2021"

[dependencies]
macroquad = "=0.4.16"
// file: src/main.rs
use macroquad::prelude::*;
mod life;
mod collision;
use life::{Event, Hero, Phase, advance_life};
use collision::{Box2, move_x, move_y};

const START: (i32, i32) = (70, 282);
const FAR: (i32, i32) = (520, 282);
const PLATFORMS: [Box2; 2] = [
    Box2 { x: 0, y: 300, w: 800, h: 36 },
    Box2 { x: 425, y: 254, w: 60, h: 8 },
];
const TRAP: Box2 = Box2 { x: 318, y: 287, w: 24, h: 13 };

fn body_at((x, y): (i32, i32)) -> Box2 {
    Box2 { x, y, w: 24, h: 18 }
}

fn draw_box(body: Box2, color: Color) {
    draw_rectangle(body.x as f32, body.y as f32, body.w as f32, body.h as f32, color);
}

fn update(hero: &mut Hero, direction: i32, jump: bool, interact: bool) {
    if !hero.can_act() {
        advance_life(hero, Event::Tick);
        return;
    }
    if jump && hero.phase == Phase::Standing {
        hero.velocity.1 = -12;
    }
    let (vx, vy) = (direction * 3, (hero.velocity.1 + 1).min(6));
    let mut body = body_at(hero.position);
    body.x = move_x(body, vx, &PLATFORMS).clamp(0, 776);
    let (y, hit) = move_y(body, vy, &PLATFORMS);
    body.y = y;
    hero.position = (body.x, body.y);
    hero.velocity = (vx, if hit { 0 } else { vy });

    if body.touches(TRAP) {
        advance_life(hero, Event::Lethal);
        println!("Deaths: {}", hero.deaths);
        return;
    }
    advance_life(hero, Event::Motion { grounded: hit && vy > 0 });
    if interact && hero.phase == Phase::Standing {
        for spot in [START, FAR] {
            if (body.x - spot.0).abs() <= 22 && body.y == spot.1 {
                advance_life(hero, Event::Activate(spot));
            }
        }
    }
}

#[macroquad::main("Capybara Hot Spring Checkpoints")]
async fn main() {
    let mut hero = Hero::new(START);
    let mut spare = 0;
    let (mut jump, mut interact) = (false, false);
    loop {
        let direction = is_key_down(KeyCode::Right) as i32 - is_key_down(KeyCode::Left) as i32;
        jump = jump || is_key_pressed(KeyCode::Space);
        interact = interact || is_key_pressed(KeyCode::E);
        let elapsed = (get_frame_time() * 1_000_000.0).round() as u64;
        spare += elapsed.min(100_000);
        while spare >= 10_000 {
            spare -= 10_000;
            update(&mut hero, direction, jump, interact);
            jump = false;
            interact = false;
        }

        clear_background(SKYBLUE);
        for p in PLATFORMS {
            draw_box(p, DARKGREEN);
        }
        draw_box(TRAP, RED);
        for spot in [START, FAR] {
            let x = spot.0 as f32 + 12.0;
            let y = spot.1 as f32;
            draw_line(x, y - 42.0, x, y + 18.0, 2.0, DARKBROWN);
            let color = if hero.checkpoint == spot { LIME } else { GRAY };
            draw_rectangle(x, y - 42.0, 18.0, 12.0, color);
        }
        let color = if hero.can_act() { BROWN } else { GRAY };
        draw_box(body_at(hero.position), color);
        draw_circle(hero.position.0 as f32 + 16.0, hero.position.1 as f32, 4.0, ORANGE);
        draw_text("Arrows: Move   Space: Jump   E: Activate flag", 16.0, 28.0, 22.0, BLACK);
        let label = format!("HP: {}   Deaths: {}", hero.hp, hero.deaths);
        draw_text(&label, 16.0, 58.0, 22.0, BLACK);
        let gear = format!("Gear: {}   Skill: {}", hero.gear, hero.skill);
        draw_text(&gear, 16.0, 84.0, 20.0, BLACK);
        if let Phase::Dead { steps_left } = hero.phase {
            draw_text(&format!("Respawn in {steps_left} steps"), 16.0, 112.0, 22.0, MAROON);
        }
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

impl Box2 {
    pub fn touches(self, other: Box2) -> bool {
        overlaps(self.x, self.w, other.x, other.w)
            && overlaps(self.y, self.h, other.y, other.h)
    }
}
// file: src/life.rs
pub const MAX_HP: u32 = 3;
const RESPAWN_STEPS: u32 = 60;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Phase {
    Standing,
    Airborne,
    Dead { steps_left: u32 },
    Respawning,
}

pub enum Event {
    Motion { grounded: bool },
    Activate((i32, i32)),
    Lethal,
    Tick,
}

pub struct Hero {
    pub phase: Phase,
    pub position: (i32, i32),
    pub velocity: (i32, i32),
    pub hp: u32,
    pub deaths: u32,
    pub checkpoint: (i32, i32),
    pub gear: &'static str,
    pub skill: &'static str,
}

impl Hero {
    pub fn new(checkpoint: (i32, i32)) -> Self {
        Self {
            phase: Phase::Standing,
            position: checkpoint,
            velocity: (0, 0),
            hp: MAX_HP,
            deaths: 0,
            checkpoint,
            gear: "Hot Spring Towel Cape",
            skill: "Orange Roll",
        }
    }

    pub fn can_act(&self) -> bool {
        self.phase == Phase::Standing || self.phase == Phase::Airborne
    }
}

pub fn advance_life(hero: &mut Hero, event: Event) {
    match (hero.phase, event) {
        (Phase::Standing | Phase::Airborne, Event::Motion { grounded }) => {
            hero.phase = if grounded { Phase::Standing } else { Phase::Airborne };
        }
        (Phase::Standing | Phase::Airborne, Event::Activate(spot)) => {
            hero.checkpoint = spot;
        }
        (Phase::Standing | Phase::Airborne, Event::Lethal) => {
            hero.hp = 0;
            hero.deaths += 1;
            hero.phase = Phase::Dead { steps_left: RESPAWN_STEPS };
        }
        (Phase::Dead { steps_left }, Event::Tick) => {
            if steps_left > 1 {
                hero.phase = Phase::Dead { steps_left: steps_left - 1 };
            } else {
                hero.position = hero.checkpoint;
                hero.velocity = (0, 0);
                hero.hp = MAX_HP;
                hero.phase = Phase::Respawning;
            }
        }
        (Phase::Respawning, Event::Tick) => hero.phase = Phase::Standing,
        _ => {}
    }
}
```

`match` 一次看「狀態、事件」這一組值。`Phase::Standing | Phase::Airborne` 表示兩種狀態都用同一條規則。最後的 `_ => {}` 表示其餘組合保持原樣，例如死亡時又收到陷阱通知。

---

## 自己試試

補上 `life.rs` 的 `advance_life`。站立或在空中時，`Motion` 依 `grounded` 切換站立或在空中，`Activate` 更新重生點。收到 `Lethal` 時把血量歸零，死亡數加一次，設定 60 步倒數。收到致命事件的那一步只開始倒數，下一次收到 `Tick` 才扣第一步。

死亡時只處理 `Tick`。倒數最後一步改成重生中，並重設位置、速度和血量。再經過一個 `Tick` 才切回站立。在死亡和重生中，其他事件都忽略。保留裝備和技能欄位。按 **Ctrl+R** 檢查。

```exercise
const MAX_HP: u32 = 3;
const RESPAWN_STEPS: u32 = 60;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Phase {
    Standing,
    Airborne,
    Dead { steps_left: u32 },
    Respawning,
}

enum Event {
    Motion { grounded: bool },
    Activate((i32, i32)),
    Lethal,
    Tick,
}

struct Hero {
    phase: Phase,
    position: (i32, i32),
    velocity: (i32, i32),
    hp: u32,
    deaths: u32,
    checkpoint: (i32, i32),
    gear: &'static str,
    skill: &'static str,
}

impl Hero {
    fn new(checkpoint: (i32, i32)) -> Self {
        Self {
            phase: Phase::Standing,
            position: checkpoint,
            velocity: (0, 0),
            hp: MAX_HP,
            deaths: 0,
            checkpoint,
            gear: "Hot Spring Towel Cape",
            skill: "Orange Roll",
        }
    }

    fn can_act(&self) -> bool {
        self.phase == Phase::Standing || self.phase == Phase::Airborne
    }
}

fn advance_life(hero: &mut Hero, event: Event) {
    todo!()
}
```

```check
fn main() {
    let mut hero = Hero::new((70, 282));
    advance_life(&mut hero, Event::Activate((520, 282)));
    advance_life(&mut hero, Event::Motion { grounded: false });
    assert_eq!(hero.phase, Phase::Airborne);

    hero.position = (320, 270);
    hero.velocity = (3, 5);
    hero.gear = "草編雨帽";
    hero.skill = "橘子翻身";
    advance_life(&mut hero, Event::Lethal);
    assert_eq!(hero.hp, 0);
    assert_eq!(hero.phase, Phase::Dead { steps_left: 60 });

    for _ in 0..59 {
        advance_life(&mut hero, Event::Lethal);
        advance_life(&mut hero, Event::Activate((999, 0)));
        advance_life(&mut hero, Event::Motion { grounded: true });
        advance_life(&mut hero, Event::Tick);
    }
    assert_eq!(hero.deaths, 1);
    assert_eq!(hero.phase, Phase::Dead { steps_left: 1 });
    assert!(!hero.can_act());
    assert_eq!(hero.position, (320, 270));

    advance_life(&mut hero, Event::Tick);
    assert_eq!(hero.phase, Phase::Respawning);
    assert_eq!(hero.position, (520, 282));
    assert_eq!(hero.velocity, (0, 0));
    assert_eq!(hero.hp, MAX_HP);
    assert_eq!((hero.gear, hero.skill), ("草編雨帽", "橘子翻身"));
    advance_life(&mut hero, Event::Lethal);
    assert!(!hero.can_act());
    assert_eq!(hero.deaths, 1);

    advance_life(&mut hero, Event::Tick);
    assert_eq!(hero.phase, Phase::Standing);
    assert!(hero.can_act());
    advance_life(&mut hero, Event::Motion { grounded: false });
    advance_life(&mut hero, Event::Motion { grounded: true });
    assert_eq!(hero.phase, Phase::Standing);
    advance_life(&mut hero, Event::Lethal);
    assert_eq!(hero.deaths, 2);
}
```

```solution
const MAX_HP: u32 = 3;
const RESPAWN_STEPS: u32 = 60;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Phase {
    Standing,
    Airborne,
    Dead { steps_left: u32 },
    Respawning,
}

enum Event {
    Motion { grounded: bool },
    Activate((i32, i32)),
    Lethal,
    Tick,
}

struct Hero {
    phase: Phase,
    position: (i32, i32),
    velocity: (i32, i32),
    hp: u32,
    deaths: u32,
    checkpoint: (i32, i32),
    gear: &'static str,
    skill: &'static str,
}

impl Hero {
    fn new(checkpoint: (i32, i32)) -> Self {
        Self {
            phase: Phase::Standing,
            position: checkpoint,
            velocity: (0, 0),
            hp: MAX_HP,
            deaths: 0,
            checkpoint,
            gear: "Hot Spring Towel Cape",
            skill: "Orange Roll",
        }
    }

    fn can_act(&self) -> bool {
        self.phase == Phase::Standing || self.phase == Phase::Airborne
    }
}

fn advance_life(hero: &mut Hero, event: Event) {
    match (hero.phase, event) {
        (Phase::Standing | Phase::Airborne, Event::Motion { grounded }) => {
            hero.phase = if grounded { Phase::Standing } else { Phase::Airborne };
        }
        (Phase::Standing | Phase::Airborne, Event::Activate(spot)) => {
            hero.checkpoint = spot;
        }
        (Phase::Standing | Phase::Airborne, Event::Lethal) => {
            hero.hp = 0;
            hero.deaths += 1;
            hero.phase = Phase::Dead { steps_left: RESPAWN_STEPS };
        }
        (Phase::Dead { steps_left }, Event::Tick) => {
            if steps_left > 1 {
                hero.phase = Phase::Dead { steps_left: steps_left - 1 };
            } else {
                hero.position = hero.checkpoint;
                hero.velocity = (0, 0);
                hero.hp = MAX_HP;
                hero.phase = Phase::Respawning;
            }
        }
        (Phase::Respawning, Event::Tick) => hero.phase = Phase::Standing,
        _ => {}
    }
}
```
