## Handle death and respawn with a state machine

Lesson 15 used an enum to show the character's state. A **state machine** adds switching rules on top, deciding how to respond to an **event** based on the current state. Touching a trap or finishing one fixed step can both be events.

| Current state | Event received | What happens next |
| --- | --- | --- |
| Standing or in the air | Motion, reporting whether it landed | If landed, standing; otherwise in the air |
| Standing or in the air | Activate a respawn point | Note the position, state stays the same |
| Standing or in the air | Touch a deadly trap | Count one death, start the countdown |
| Dead | One fixed step passes | Countdown goes down by one, and when it runs out, return to the respawn point |
| Respawning | One fixed step passes | Return to standing, and the next fixed step can be controlled |

> ⚠️ Intuition trap
>
> One frame can catch up several fixed steps, and the character may still be sitting on the trap. Only let a living character receive deadly events, and the death count goes up just once. The countdown follows fixed steps, so how many pictures got drawn never changes how long you still have to wait.

---

## A test run between two hot-spring flags

The left flag is already active at the start. Walk on the ground with the left and right keys into the red trap, and after 60 steps you'll return to the left flag. Then try jumping over the trap with the space bar, and press E near the right flag to turn the second one green. Walk back into the trap, and this time you return to the right flag. Both flags stand on flat ground, so there's ground under your feet when you go back.

When switching to "Respawning", move the position back to the respawn point the character noted, refill the health, and zero both the horizontal and vertical speeds. The Hot-Spring Towel Cape and the learned Orange Roll skill stay in their original fields.

Switch to `life.rs` in the file menu to see how events get into `advance_life`. Each fixed step, the game first checks whether the character can act. If it's counting down or respawning, only `Tick` is handed over. Only when it can act does the game update the position, check traps, and take the action of activating a flag. If it hits a trap in the same step, death is handled first. The step length stays at 10 milliseconds, so a 60-step death countdown is 600 milliseconds.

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
            gear: "Hot-Spring Towel Cape",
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

`match` looks at the pair "state, event" together. `Phase::Standing | Phase::Airborne` means both states use the same rule. The final `_ => {}` means any other combination stays as it is, such as getting a trap notice while dead.

---

## Try it yourself

Fill in `advance_life` in `life.rs`. While standing or in the air, `Motion` switches between standing and in the air according to `grounded`, and `Activate` updates the respawn point. On `Lethal`, set health to zero, add one to the death count, and set a 60-step countdown. The step that receives the deadly event only starts the countdown, and the first step is only subtracted when the next `Tick` arrives.

While dead, handle only `Tick`. On the last countdown step, switch to respawning and reset the position, speed, and health. Only after one more `Tick` do you switch back to standing. While dead and respawning, ignore all other events. Keep the gear and skill fields. Press **Ctrl+R** to check.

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
            gear: "Hot-Spring Towel Cape",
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
    hero.gear = "Straw Rain Hat";
    hero.skill = "Orange Roll";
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
    assert_eq!((hero.gear, hero.skill), ("Straw Rain Hat", "Orange Roll"));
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
            gear: "Hot-Spring Towel Cape",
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
