## The game only needs to know what the player wants to do

Lesson 15 used enums to show several possible values, and Lesson 18 used lookup tables to find matching data. Here the same methods turn the keys a device sends into game **actions**. The jump rule handles `Jump` when it receives it. If you change the key or plug in a gamepad, only the lookup layer changes.

| Action | Keyboard | Gamepad |
| --- | --- | --- |
| Left, right | Left and right arrow keys | D-pad left and right |
| Jump | Space bar | Bottom face button |
| Interact | E | Left face button |

In a game, **held** means the key is still down right now, such as walking right continuously. **Just pressed** means only the moment it went from not pressed to pressed, such as asking for one jump. macroquad reads these two situations with `is_key_down` and `is_key_pressed`.

macroquad 0.4.16's built-in input can read the keyboard, but it has no interface that reads desktop gamepads directly. This window example can be played with the keyboard. The gamepad inputs in the table will be tested with ordinary data in the exercise. Later, when you connect a physical gamepad, you can use `gilrs`, a common Rust package, to read the device, then turn its buttons into the same table's input. [macroquad input docs](https://docs.rs/macroquad/0.4.16/macroquad/input/) | [gilrs docs](https://docs.rs/gilrs/latest/gilrs/)

---

## Save this short press for the next step

In Lesson 64, one frame might have no update. When that happens, first note the jump and the interact. If some frame does three update steps, the first step takes the request and clears it, and the other two steps don't receive the same request. If the same action is pressed twice before it's taken, only one request is kept here.

> ⚠️ Intuition trap
>
> If every frame directly sets `jump` to "was it just pressed this frame", a frame with no update leaves a hidden problem. The next frame usually has no new press event, so the old short press gets overwritten.

Look at `BINDINGS` in `controls.rs`: one input maps to one action. The `if` in a `match` is an extra condition, so a branch is entered only when the action matches and the condition holds. Try holding the space bar: the hop happens only once. Pressing E toggles the hot-spring lantern, and you have to release and press again to toggle it back.

```cargo window
// file: Cargo.toml
[package]
name = "ferris_input_actions"
version = "0.1.0"
edition = "2021"

[dependencies]
macroquad = "=0.4.16"
// file: src/main.rs
use macroquad::prelude::*;
mod controls;
use controls::{Action, Button, Pending, action_for};

#[macroquad::main("Capybara Hot Spring Controls")]
async fn main() {
    let mut spare = 0;
    let mut pending = Pending::default();
    let mut x: f32 = 30.0;
    let mut hop: u32 = 0;
    let mut lantern = false;
    loop {
        let mut direction = 0.0;
        for (key, button) in [
            (KeyCode::Left, Button::LeftKey),
            (KeyCode::Right, Button::RightKey),
            (KeyCode::Space, Button::Space),
            (KeyCode::E, Button::E),
        ] {
            if let Some(action) = action_for(button) {
                match action {
                    Action::Left if is_key_down(key) => direction -= 1.0,
                    Action::Right if is_key_down(key) => direction += 1.0,
                    _ if is_key_pressed(key) => pending.record(action),
                    _ => {}
                }
            }
        }
        let elapsed = (get_frame_time() * 1_000_000.0).round() as u64;
        spare += elapsed.min(100_000);
        while spare >= 10_000 {
            spare -= 10_000;
            let (jump, interact) = pending.take();
            if jump {
                hop = 18;
            }
            if interact {
                lantern = !lantern;
            }
            x = (x + direction * 2.0).max(0.0).min((screen_width() - 24.0).max(0.0));
            if hop > 0 {
                hop -= 1;
            }
        }

        clear_background(SKYBLUE);
        draw_rectangle(0.0, 108.0, screen_width(), 12.0, DARKGREEN);
        let y = if hop > 0 { 64.0 } else { 90.0 };
        draw_rectangle(x, y, 24.0, 18.0, BROWN);
        draw_circle(x + 16.0, y, 4.0, ORANGE);
        draw_circle(26.0, 34.0, 10.0, if lantern { GOLD } else { GRAY });
        draw_text("Arrows: Move   Space: Hop   E: Lantern", 48.0, 40.0, 22.0, BLACK);
        next_frame().await;
    }
}
// file: src/controls.rs
#[allow(dead_code)] // The desktop gamepad adapter can supply these inputs later.
#[derive(Clone, Copy, PartialEq)]
pub enum Button {
    LeftKey, RightKey, Space, E, PadLeft, PadRight, PadSouth, PadWest, Other,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Action {
    Left, Right, Jump, Interact,
}

const BINDINGS: [(Button, Action); 8] = [
    (Button::LeftKey, Action::Left),
    (Button::RightKey, Action::Right),
    (Button::Space, Action::Jump),
    (Button::E, Action::Interact),
    (Button::PadLeft, Action::Left),
    (Button::PadRight, Action::Right),
    (Button::PadSouth, Action::Jump),
    (Button::PadWest, Action::Interact),
];

pub fn action_for(button: Button) -> Option<Action> {
    for (bound, action) in BINDINGS {
        if bound == button {
            return Some(action);
        }
    }
    None
}

#[derive(Default)]
pub struct Pending {
    jump: bool,
    interact: bool,
}

impl Pending {
    pub fn record(&mut self, action: Action) {
        match action {
            Action::Jump => self.jump = true,
            Action::Interact => self.interact = true,
            _ => {}
        }
    }

    pub fn take(&mut self) -> (bool, bool) {
        let actions = (self.jump, self.interact);
        self.jump = false;
        self.interact = false;
        actions
    }
}
```

Gamepad buttons and unmapped buttons are also listed in `Button`. `#[allow(dead_code)]` makes the compiler skip the warning about these options not being used yet. `#[derive(Default)]` lets `Pending::default()` set both boolean fields to `false`. For now the jump temporarily lifts the character with a countdown. Velocity, gravity, and landing checks come in Lesson 67.

---

## Try it yourself

Fill in the two gaps in `controls.rs`. `action_for` checks the table one entry at a time, and returns `None` if nothing matches. `take` returns the current `(jump, interact)` and clears both fields. A frame with no update doesn't call `take`, so the short presses saved by `record` must be kept. Press **Ctrl+R** to check.

```exercise
#[derive(Clone, Copy, PartialEq)]
enum Button {
    LeftKey, RightKey, Space, E, PadLeft, PadRight, PadSouth, PadWest, Other,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Action {
    Left, Right, Jump, Interact,
}

const BINDINGS: [(Button, Action); 8] = [
    (Button::LeftKey, Action::Left),
    (Button::RightKey, Action::Right),
    (Button::Space, Action::Jump),
    (Button::E, Action::Interact),
    (Button::PadLeft, Action::Left),
    (Button::PadRight, Action::Right),
    (Button::PadSouth, Action::Jump),
    (Button::PadWest, Action::Interact),
];

fn action_for(button: Button) -> Option<Action> {
    todo!()
}

#[derive(Default)]
struct Pending {
    jump: bool,
    interact: bool,
}

impl Pending {
    fn record(&mut self, action: Action) {
        match action {
            Action::Jump => self.jump = true,
            Action::Interact => self.interact = true,
            _ => {}
        }
    }

    fn take(&mut self) -> (bool, bool) {
        todo!()
    }
}
```

```check
fn main() {
    for (key, pad, action) in [
        (Button::LeftKey, Button::PadLeft, Action::Left),
        (Button::RightKey, Button::PadRight, Action::Right),
        (Button::Space, Button::PadSouth, Action::Jump),
        (Button::E, Button::PadWest, Action::Interact),
    ] {
        assert_eq!(action_for(key), Some(action));
        assert_eq!(action_for(pad), Some(action));
    }
    assert_eq!(action_for(Button::Other), None);

    let mut pending = Pending::default();
    pending.record(action_for(Button::PadSouth).unwrap());
    for _ in 0..0 {
        pending.take();
    }
    pending.record(action_for(Button::E).unwrap());
    assert_eq!(pending.take(), (true, true));
    assert_eq!(pending.take(), (false, false));
    pending.record(action_for(Button::Space).unwrap());
    assert_eq!(pending.take(), (true, false));
}
```

```solution
#[derive(Clone, Copy, PartialEq)]
enum Button {
    LeftKey, RightKey, Space, E, PadLeft, PadRight, PadSouth, PadWest, Other,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Action {
    Left, Right, Jump, Interact,
}

const BINDINGS: [(Button, Action); 8] = [
    (Button::LeftKey, Action::Left),
    (Button::RightKey, Action::Right),
    (Button::Space, Action::Jump),
    (Button::E, Action::Interact),
    (Button::PadLeft, Action::Left),
    (Button::PadRight, Action::Right),
    (Button::PadSouth, Action::Jump),
    (Button::PadWest, Action::Interact),
];

fn action_for(button: Button) -> Option<Action> {
    for (bound, action) in BINDINGS {
        if bound == button {
            return Some(action);
        }
    }
    None
}

#[derive(Default)]
struct Pending {
    jump: bool,
    interact: bool,
}

impl Pending {
    fn record(&mut self, action: Action) {
        match action {
            Action::Jump => self.jump = true,
            Action::Interact => self.interact = true,
            _ => {}
        }
    }

    fn take(&mut self) -> (bool, bool) {
        let actions = (self.jump, self.interact);
        self.jump = false;
        self.interact = false;
        actions
    }
}
```
