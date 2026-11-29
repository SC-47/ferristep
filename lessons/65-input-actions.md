## 遊戲只要知道玩家想做什麼

第 15 課用列舉表示幾種可能的值，第 18 課用查表找對應的資料。這裡用同一個方法，把裝置送來的按鍵轉成遊戲的**動作**。跳躍規則收到 `Jump` 就處理跳躍。換了按鍵或接上手把，改的是查表的那一層。

| 動作 | 鍵盤 | 手把 |
| --- | --- | --- |
| 往左、往右 | 左、右方向鍵 | 十字鍵左、右 |
| 跳起來 | 空白鍵 | 下方的面按鈕 |
| 互動 | E | 左方的面按鈕 |

遊戲裡的**按住**表示這個按鍵現在仍是按下的，例如持續往右。**剛按下**只表示從沒按到按下的那一刻，例如請求跳一次。macroquad 用 `is_key_down` 和 `is_key_pressed` 分別讀這兩種狀況。

macroquad 0.4.16 的內建輸入能讀鍵盤，沒有直接讀取桌面手把的介面。這個視窗範例可用鍵盤操作。表裡的手把輸入會在練習中用普通的資料測試，日後接實體手把時可用常見的 Rust 套件 `gilrs` 讀取裝置，再把按鈕轉成同一張表的輸入。[macroquad 輸入文件](https://docs.rs/macroquad/0.4.16/macroquad/input/) · [gilrs 文件](https://docs.rs/gilrs/latest/gilrs/)

---

## 把這次短按留給下一步

第 64 課的一幀可能沒有更新。這時先把跳躍和互動記下來。某一幀如果做了三步更新，第一步取走請求並清空，後兩步就收不到同一筆請求。如果同一個動作在取走前按了兩次，這裡只留一筆請求。

> ⚠️ 直覺陷阱
>
> 每一幀直接把 `jump` 改成「這幀是否剛按下」，會在沒有更新的那一幀留下隱患。下一幀通常已經沒有新的按下事件，舊的短按就會被蓋掉。

在 `controls.rs` 裡看 `BINDINGS`，一個輸入對應一個動作。`match` 裡的 `if` 是額外條件，只有動作相符且條件成立才進入那個分支。試試按住空白鍵，抬起效果只出現一次。按 E 會切換溫泉燈，放開再按才會切回來。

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

手把和未對應的按鈕也列在 `Button` 裡。`#[allow(dead_code)]` 讓編譯器略過尚未使用這些選項的警告。`#[derive(Default)]` 讓 `Pending::default()` 把兩個布林欄位都設成 `false`。跳躍目前用倒數暫時抬高角色，到第 67 課才會加入速度、重力和落地判斷。

---

## 自己試試

補上 `controls.rs` 的兩個缺口。`action_for` 逐項查表，找不到對應就回傳 `None`。`take` 回傳目前的 `(跳躍, 互動)` 並清空兩個欄位。沒有更新的幀不呼叫 `take`，這時 `record` 記下的短按要能保留。按 **Ctrl+R** 檢查。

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
