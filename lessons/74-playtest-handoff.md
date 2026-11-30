## 設計一條每個人都能重走的路

把第 68 課的旗子和陷阱，接上第 69 課的泡湯磁吸與橘光招手。左岸的鐵片要靠磁力拉來，右岸的藍珠要送到光源，兩個都到位才開出口。卡比巴拉可以換武器、裝備和外觀，讓測試者也能檢查這些選擇是否互相影響。

**驗收**就是用事先寫好的步驟和預期結果，確認交付的成品符合要求。發給測試者第 73 課的對應平台成品，請他從新局開始，照同一條路走一遍。先說清楚遊戲版本、平台、架構和按鍵，並記下這是第幾輪測試。

| 走法 | 預期看到的結果 |
| --- | --- |
| 選橘之鏢和溫泉毛巾披風，再切換外觀 | 外觀改了，欄位仍選著原武器和裝備 |
| 啟用泡湯磁吸，走近左岸鐵片 | 鐵片靠近角色，收集欄變為 1 |
| 在紅色陷阱前按空白鍵，向右跳過去，走近右旗按 E | 右旗生效 |
| 回頭踩進陷阱 | 回到右旗，保留配置與已收集的鐵片 |
| 復活後開啟橘光招手，等藍珠進入光源，再走到出口 | 門打開，顯示通關 |

> ⚠️ 直覺陷阱
>
> 作者走過一次，可能是因為早就知道要按 E。把「走到旗子」與「啟用旗子」分開記，才看得出是提示讓人漏按，還是程式收到動作後沒更新。中文也要檢查是否讀得清楚，特別是最小視窗裡的復活提示。

---

## 專案｜卡比巴拉溫泉道

按 **Ctrl+R** 試跑這個關卡。左右鍵移動，空白鍵跳躍，E 啟用旗子。M、L 選用兩招，W、G 切換武器和裝備，C 切換外觀。先看 `trial.rs` 裡的兩個收集條件，再回到第 68 課的固定步和狀態機。出口用一塊碰撞牆表示，兩個條件成立後便移走這塊牆。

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

關卡範例先用英文標籤、程式畫的形狀和單次遊玩的進度。要交給測試者，將它放進自己的 Cargo 專案，依序完成下面幾件事。

1. 把第 66 課的畫布、相機和整數縮放接回來，並讓第 65 課的輸入對應送出移動、跳躍、啟用旗子等動作。關卡範例用鍵盤即可走完全程。
2. 用第 70 課的路徑和第 48 課的存讀方式，讓遊戲離開後能還原旗子、技能和配置。旗子可以記成「左」或「右」，讀回時再用關卡的座標。把第 71 課的繁中字型接到武器、技能與復活提示，並附上授權。
3. 把第 72 課的圖和地圖接上，或依照自己的實際資源修改發佈清單。用第 73 課的矩陣產出測試包。這個專案的規則測試會在終端機的 `cargo test` 驗證兩個道具都收集後才開門。三個平台都用各自的成品實玩，再做關閉和重開的存讀檢查。

---

## 把一句「卡住了」變成可重現的紀錄

照第 47 課的方式，記下成品版本、系統與架構、當時的配置、重走步驟、預期結果和實際結果。若有死亡，補上關卡位置、死亡原因和最近啟用的旗子。這些資訊可以讓下一位測試者從相同狀態重走。

| 欄位 | 例子 |
| --- | --- |
| 成品 | 0.1.0，Windows x86_64，第 2 輪 |
| 配置 | 橘之鏢、溫泉毛巾披風，泡湯磁吸開，橘光招手關 |
| 重走步驟 | 跳到右岸，在右旗旁按 E，回頭踩中央的紅色陷阱 |
| 預期 | 倒數結束後在右旗復活 |
| 實際 | 旗子曾變綠，角色卻回到左旗 |

每個平台都留一份同樣格式的紀錄。若問題只在某個平台出現，就把那個成品和環境留給下一位測試者。修正後用新版本重走同一組步驟，再確認其他平台仍能完成。

---

## 自己試試

`completed` 依照事件先後查收集鐵片、啟用右旗、碰到陷阱、在右旗復活、開門和通關。依序出現就算通過，允許插入其他事件或重複事件。若通關前出現 `Quit`，或已經收到 `Finish` 卻缺少先前任何一項，回傳 `false`。

另一份資料是測試者的筆記。`report_ready` 檢查版本、環境、配置、重走步驟、預期與實際是否都有填。環境欄會填系統和架構。空字串或只有空白都算沒填，`trim()` 可以去掉兩端空白。重走步驟至少一個，每一步都要有內容。按 **Ctrl+R** 檢查。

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
        version: "0.1.0", environment: "Windows x86_64", loadout: "橘之鏢、泡湯磁吸",
        steps: &["啟用右旗", "踩中央陷阱"], expected: "回右旗", actual: "回左旗",
    };
    assert!(report_ready(&report));
    assert!(!report_ready(&Report { steps: &[], ..report }));
    assert!(!report_ready(&Report { steps: &["踩中央陷阱", " \t "], ..report }));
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

## 帶得走的觀念

- **更新和顯示可以各有節奏。** 固定時間步長讓移動、吸引和復活倒數使用同一把尺。使用者看到的畫面可以用自己的速度刷新。
- **先說清楚規則，再接上外部設備。** 把按鍵變成動作、把磁力變成可算的位移、把存檔位置當成可以傳入的資料，就能用小測試重走邊界情形。
- **交付包含資源和使用者資料。** 遊戲帶著自己需要的字型，進度放進系統提供的使用者資料目錄。編譯和測試跑完後，用成品驗收開啟、操作、閱讀和存讀。
- **讓其他人可以重做一次。** 留下版本、環境、起始狀態、步驟和預期結果，讓修正前後能用同一條路比較。

這些觀念也能用在其他語言和程式裡。這一路用 Rust 的列舉表示狀態，用 `Option` 和 `Result` 表達有無與失敗，用 Cargo 建置和測試。換一套工具時，可以沿用同一張驗收表。
