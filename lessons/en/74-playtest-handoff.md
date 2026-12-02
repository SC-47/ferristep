## Design a route everyone can walk again

Connect lesson 68's flags and trap to lesson 69's Soak Magnet and Orange Beacon. The iron scrap on the left bank is pulled in by magnetism, and the blue bead on the right bank is guided to the light. The exit opens only when both are done. Capybara can swap weapons, gear, and looks, so testers can also check whether those choices affect each other.

**Acceptance testing** means using steps and expected results written in advance to confirm that the delivered product meets the requirements. Give testers the matching platform build from lesson 73, and ask them to start a new game and walk the same route. Say clearly which game version, platform, architecture, and keys to use, and write down which test round this is.

| What to do | What you should see |
| --- | --- |
| Choose the Orange Dart and the Hot-Spring Towel Cape, then switch the look | The look changes, and the slots still hold the original weapon and gear |
| Turn on the Soak Magnet and walk near the iron scrap on the left bank | The scrap moves toward the character, and the collection count becomes 1 |
| In front of the red trap, press Space, jump right over it, walk up to the right-hand flag and press E | The right-hand flag takes effect |
| Walk back and step into the trap | Capybara returns to the right-hand flag, keeping the setup and the scrap already collected |
| After reviving, turn on the Orange Beacon, wait for the blue bead to reach the light, then walk to the exit | The door opens and the clear message appears |

> ⚠️ Intuition trap
>
> The author walked it once, perhaps because they already knew to press E. Record “walked up to the flag” and “activated the flag” separately, and you can tell whether a hint made someone forget the key or the program didn't update after receiving the action. Also check that the text is readable, especially the revive message in the smallest window.

---

## Project — Capybara's Hot Spring Trail

Press **Ctrl+R** to try this level. Left and right arrows move, Space jumps, and E activates a flag. M and L toggle the two skills, W and G switch weapon and gear, and C changes the look. First read the two collection conditions in `trial.rs`, then go back to lesson 68's fixed step and state machine. The exit is a single collision wall, which is removed once both conditions are met.

```cargo window
// file: Cargo.toml
[package]
name = "capybara_game"
version = "0.1.0"
edition = "2021"

[dependencies]
macroquad = "=0.4.16"
// file: src/main.rs
use macroquad::prelude::*;
mod life;
mod collision;
mod attraction;
mod trial;
use life::{Event, Hero, Phase, advance_life};
use collision::{Box2, move_x, move_y};
use trial::Trial;

const START: (i32, i32) = (70, 282);
const FAR: (i32, i32) = (520, 282);
const PLATFORMS: [Box2; 3] = [
    Box2 { x: 0, y: 300, w: 800, h: 36 },
    Box2 { x: 425, y: 254, w: 60, h: 8 },
    Box2 { x: 640, y: 0, w: 16, h: 300 },
];
const TRAP: Box2 = Box2 { x: 318, y: 287, w: 24, h: 13 };

fn body_at((x, y): (i32, i32)) -> Box2 {
    Box2 { x, y, w: 24, h: 18 }
}

fn draw_box(body: Box2, color: Color) {
    draw_rectangle(body.x as f32, body.y as f32, body.w as f32, body.h as f32, color);
}

fn update(hero: &mut Hero, direction: i32, jump: bool, interact: bool, trial: &mut Trial) {
    if !hero.can_act() {
        advance_life(hero, Event::Tick);
        return;
    }
    if jump && hero.phase == Phase::Standing {
        hero.velocity.1 = -12;
    }
    let (vx, vy) = (direction * 3, (hero.velocity.1 + 1).min(6));
    let mut body = body_at(hero.position);
    let platforms = if trial.gate_open() { &PLATFORMS[..2] } else { &PLATFORMS[..] };
    body.x = move_x(body, vx, platforms).clamp(0, 776);
    let (y, hit) = move_y(body, vy, platforms);
    body.y = y;
    hero.position = (body.x, body.y);
    hero.velocity = (vx, if hit { 0 } else { vy });

    if body.touches(TRAP) {
        advance_life(hero, Event::Lethal);
        println!("Death {} at {:?}: hot spring trap; checkpoint {:?}; magnet {} light {}",
            hero.deaths, hero.position, hero.checkpoint, trial.magnet, trial.light);
        return;
    }
    advance_life(hero, Event::Motion { grounded: hit && vy > 0 });
    if interact && hero.phase == Phase::Standing {
        for spot in [START, FAR] {
            if (body.x - spot.0).abs() <= 22 && body.y == spot.1 {
                advance_life(hero, Event::Activate(spot));
                println!("Checkpoint: {spot:?}");
            }
        }
    }
    trial.update(vec2(body.x as f32 + 12.0, body.y as f32 + 9.0));
}

#[macroquad::main("Capybara Hot Spring Trail")]
async fn main() {
    let mut hero = Hero::new(START);
    let mut trial = Trial::new();
    let (mut orange_dart, mut towel, mut orange_look) = (true, true, true);
    let mut spare = 0;
    let (mut jump, mut interact) = (false, false);
    loop {
        let direction = is_key_down(KeyCode::Right) as i32 - is_key_down(KeyCode::Left) as i32;
        if is_key_pressed(KeyCode::M) { trial.magnet = !trial.magnet; }
        if is_key_pressed(KeyCode::L) { trial.light = !trial.light; }
        if is_key_pressed(KeyCode::W) { orange_dart = !orange_dart; }
        if is_key_pressed(KeyCode::G) { towel = !towel; }
        if is_key_pressed(KeyCode::C) { orange_look = !orange_look; }
        jump = jump || is_key_pressed(KeyCode::Space);
        interact = interact || is_key_pressed(KeyCode::E);
        let elapsed = (get_frame_time() * 1_000_000.0).round() as u64;
        spare += elapsed.min(100_000);
        while spare >= 10_000 {
            spare -= 10_000;
            update(&mut hero, direction, jump, interact, &mut trial);
            jump = false;
            interact = false;
        }

        clear_background(SKYBLUE);
        for &p in &PLATFORMS[..2] {
            draw_box(p, DARKGREEN);
        }
        if !trial.gate_open() {
            draw_box(PLATFORMS[2], DARKGRAY);
        }
        trial.draw();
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
        let hat = if orange_look { ORANGE } else { LIME };
        draw_circle(hero.position.0 as f32 + 16.0, hero.position.1 as f32, 4.0, hat);
        draw_text("Arrows: Move   Space: Jump   E: Activate flag", 16.0, 28.0, 22.0, BLACK);
        let label = format!("HP: {}   Deaths: {}", hero.hp, hero.deaths);
        draw_text(&label, 16.0, 58.0, 22.0, BLACK);
        let weapon = if orange_dart { "Orange Dart" } else { "Reed Wand" };
        let gear = if towel { "Hot Spring Towel Cape" } else { "Reed Vest" };
        let loadout = format!("W: {weapon}   G: {gear}   C: Change look");
        draw_text(&loadout, 16.0, 84.0, 20.0, BLACK);
        let skills = format!("M: Magnet {}   L: Light {}   Tokens: {} / 2",
            trial.magnet, trial.light, trial.collected());
        draw_text(&skills, 16.0, 110.0, 20.0, BLACK);
        if let Phase::Dead { steps_left } = hero.phase {
            draw_text(&format!("Respawn in {steps_left} steps"), 16.0, 136.0, 22.0, MAROON);
        }
        if hero.position.0 >= 720 {
            draw_text("Hot Spring Trail cleared!", 16.0, 164.0, 26.0, DARKGREEN);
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
// file: src/attraction.rs
use macroquad::prelude::*;

pub fn pull(item: Vec2, source: Vec2, range: f32, strength: f32) -> Vec2 {
    let offset = source - item;
    let distance = offset.length();
    if distance == 0.0 || distance >= range {
        return Vec2::ZERO;
    }
    let step = ((range - distance) * strength).clamp(0.0, 3.0).min(distance);
    offset / distance * step
}
// file: src/trial.rs
use macroquad::prelude::*;
use crate::attraction::pull;

const LAMP: Vec2 = Vec2::new(570.0, 180.0);

pub struct Trial {
    pub magnet: bool,
    pub light: bool,
    iron: Option<Vec2>,
    bead: Option<Vec2>,
}

impl Trial {
    pub fn new() -> Self {
        Self {
            magnet: false,
            light: false,
            iron: Some(vec2(170.0, 252.0)),
            bead: Some(vec2(468.0, 210.0)),
        }
    }

    pub fn update(&mut self, hero: Vec2) {
        if self.magnet {
            if let Some(iron) = self.iron {
                let next = iron + pull(iron, hero, 120.0, 0.05);
                self.iron = if next.distance(hero) <= 8.0 { None } else { Some(next) };
            }
        }
        if self.light {
            if let Some(bead) = self.bead {
                let next = bead + pull(bead, LAMP, 120.0, 0.05);
                self.bead = if next.distance(LAMP) <= 8.0 { None } else { Some(next) };
            }
        }
    }

    pub fn collected(&self) -> u8 {
        self.iron.is_none() as u8 + self.bead.is_none() as u8
    }

    pub fn gate_open(&self) -> bool {
        self.collected() == 2
    }

    pub fn draw(&self) {
        draw_circle(LAMP.x, LAMP.y, 12.0, YELLOW);
        if let Some(iron) = self.iron {
            draw_circle(iron.x, iron.y, 7.0, DARKGRAY);
        }
        if let Some(bead) = self.bead {
            draw_circle(bead.x, bead.y, 7.0, BLUE);
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn both_tokens_are_needed_to_open_the_gate() {
        let mut trial = Trial::new();
        trial.magnet = true;
        for _ in 0..200 {
            trial.update(vec2(170.0, 291.0));
        }
        assert_eq!(trial.collected(), 1);
        assert!(!trial.gate_open());

        trial.light = true;
        for _ in 0..200 {
            trial.update(vec2(520.0, 291.0));
        }
        assert!(trial.gate_open());
    }
}
```

The level example uses English labels, shapes drawn by code, and progress for a single play session. To hand it to testers, put it in your own Cargo project and finish these things in order.

1. Bring back lesson 66's canvas, camera, and whole-number scaling, and map lesson 65's input to actions such as move, jump, and activate flag. The level example can be played all the way through with the keyboard.
2. Use lesson 70's path and lesson 48's save and load so the game can restore flags, skills, and the setup after you quit. A flag can be saved as “left” or “right”, and turned back into level coordinates when loaded. Connect lesson 71's bundled font to the weapon, skill, and revive text, and ship its license.
3. Connect lesson 72's image and map, or edit the release list to match your real assets. Use lesson 73's matrix to produce test packages. This project's rule test runs with `cargo test` in the terminal and checks that the door only opens once both items are collected. Play each of the three platforms' builds for real, then check saving and loading by closing and reopening.

---

## Turn “it's stuck” into a record you can reproduce

Following lesson 47, write down the build version, system and architecture, the setup at the time, the steps to replay, the expected result, and the actual result. If there was a death, add the level position, the cause of death, and the most recently activated flag. This information lets the next tester replay from the same state.

| Field | Example |
| --- | --- |
| Build | 0.1.0, Windows x86_64, round 2 |
| Setup | Orange Dart, Hot-Spring Towel Cape, Soak Magnet on, Orange Beacon off |
| Steps to replay | Jump to the right bank, press E next to the right-hand flag, walk back and step on the red trap in the middle |
| Expected | Revive at the right-hand flag after the countdown |
| Actual | The flag turned green once, but the character went back to the left flag |

Keep a record in the same format for each platform. If a problem only shows up on one platform, keep that build and environment for the next tester. After a fix, replay the same steps with the new version, then confirm the other platforms can still finish.

---

## Try it yourself

`completed` looks at events in order: collect the iron scrap, activate the right-hand flag, hit the trap, revive at the right-hand flag, open the door, and clear the level. If they appear in that order, it passes. Other events and repeated events in between are allowed. If `Quit` appears before clearing, or `Finish` arrives while any earlier item is missing, return `false`.

The other piece of data is a tester's notes. `report_ready` checks that the version, environment, setup, steps to replay, expected result, and actual result are all filled in. The environment field holds the system and architecture. An empty string or one with only whitespace counts as not filled in, and `trim()` removes whitespace at both ends. There must be at least one step to replay, and every step needs content. Press **Ctrl+R** to check.

```exercise
#[derive(Clone, Copy, PartialEq, Eq)]
enum Event { Iron, FlagRight, Trap, RespawnRight, Gate, Move, Finish, Quit }

fn completed(events: &[Event]) -> bool {
    todo!()
}

struct Report<'a> {
    version: &'a str,
    environment: &'a str,
    loadout: &'a str,
    steps: &'a [&'a str],
    expected: &'a str,
    actual: &'a str,
}

fn report_ready(report: &Report<'_>) -> bool {
    todo!()
}
```

```check
fn main() {
    use Event::*;
    assert!(completed(&[Iron, FlagRight, Trap, RespawnRight, Gate, Finish]));
    assert!(completed(&[Move, Iron, FlagRight, FlagRight, Trap, Move, RespawnRight, Gate, Finish, Quit]));
    assert!(!completed(&[Iron, Trap, RespawnRight, Gate, Finish]));
    assert!(!completed(&[Iron, Trap, FlagRight, RespawnRight, Gate, Finish]));
    assert!(!completed(&[Iron, FlagRight, Quit, Trap, RespawnRight, Gate, Finish]));
    assert!(!completed(&[Iron, FlagRight, Trap, Finish, RespawnRight, Gate, Finish]));
    assert!(!completed(&[Iron, FlagRight, Trap, RespawnRight, Gate]));
    assert!(!completed(&[]));

    let report = Report {
        version: "0.1.0", environment: "Windows x86_64", loadout: "Orange Dart, Soak Magnet",
        steps: &["Activate the right flag", "Step on the middle trap"], expected: "Back at the right flag", actual: "Back at the left flag",
    };
    assert!(report_ready(&report));
    assert!(!report_ready(&Report { steps: &[], ..report }));
    assert!(!report_ready(&Report { steps: &["Step on the middle trap", " \t "], ..report }));
    assert!(!report_ready(&Report { environment: " ", ..report }));
    assert!(!report_ready(&Report { expected: "", ..report }));
    assert!(!report_ready(&Report { actual: "", ..report }));
}
```

```solution
#[derive(Clone, Copy, PartialEq, Eq)]
enum Event { Iron, FlagRight, Trap, RespawnRight, Gate, Move, Finish, Quit }

fn completed(events: &[Event]) -> bool {
    use Event::*;
    let needed = [Iron, FlagRight, Trap, RespawnRight, Gate];
    let mut next = 0;
    for &event in events {
        match event {
            Quit => return false,
            Finish => return next == needed.len(),
            _ if needed.get(next) == Some(&event) => next += 1,
            _ => {}
        }
    }
    false
}

struct Report<'a> {
    version: &'a str,
    environment: &'a str,
    loadout: &'a str,
    steps: &'a [&'a str],
    expected: &'a str,
    actual: &'a str,
}

fn report_ready(report: &Report<'_>) -> bool {
    let fields = [report.version, report.environment, report.loadout, report.expected, report.actual];
    fields.iter().all(|field| !field.trim().is_empty())
        && !report.steps.is_empty()
        && report.steps.iter().all(|step| !step.trim().is_empty())
}
```

---

## What you can take with you

- **Updating and drawing can each have their own rhythm.** A fixed time step lets movement, attraction, and the revive countdown use the same ruler. What the user sees can refresh at its own speed.
- **State the rules first, then connect outside devices.** Turn keys into actions, magnetism into a distance you can calculate, and the save location into data you can pass in, and small tests can replay the edge cases.
- **Shipping includes assets and user data.** The game carries the font it needs, and progress goes in the user data folder the system provides. After building and testing, check the release itself for opening, controls, reading, and saving and loading.
- **Let someone else do it again.** Leave the version, environment, starting state, steps, and expected result, so a fix can be compared before and after along the same route.

These ideas work in other languages and programs too. Along the way you used Rust enums for state, `Option` and `Result` for presence and failure, and Cargo for building and testing. When you change tools, you can keep the same acceptance table.
