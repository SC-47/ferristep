## 固定時間步長，讓快慢機器走一樣遠

上一課每畫一幀，卡比巴拉就走一步。若一台機器每秒畫 60 張，另一台畫 120 張，第二台的角色會走兩倍遠。

**固定時間步長**是每次更新都代表相同長度的遊戲時間。這裡每一步代表 10 毫秒，卡比巴拉每步走 1 單位。每次要畫新的一幀時，先把剛經過的時間加到「還沒用掉的時間」裡。這個保存餘量的數值叫**累加器**。只要存滿 10 毫秒，就做一步並扣掉 10 毫秒。

| 這幀經過 | 加上前一幀餘量 | 更新次數 | 留給下一幀 |
| --- | --- | --- | --- |
| 7 毫秒 | 7 毫秒 | 0 | 7 毫秒 |
| 18 毫秒 | 25 毫秒 | 2 | 5 毫秒 |
| 5 毫秒 | 10 毫秒 | 1 | 0 毫秒 |

> ⚠️ 直覺陷阱
>
> 畫一幀可以做零次、一次或多次更新。若 7 毫秒時把餘量丟掉，後面的更新就少算了這 7 毫秒。最後一列剛好夠走一步，所以迴圈條件用「大於或等於」。

---

## 先補做固定步，再畫一幀

`get_frame_time()` 回傳前一幀花的秒數。程式把它乘上一百萬再四捨五入，從秒換成整數微秒。1 毫秒等於 1,000 微秒，所以程式用 10,000 微秒當一步。用同一份規則可以比較不同的分幀方式。

遇到很長的一幀，例如視窗暫停後一次回報 2 秒，先用 `.min(...)` 取較小值，把單幀最多算到 100 毫秒。超出的時間刻意捨去，因此卡住時遊戲時間會少走一段，但恢復後最多補十步。

```cargo window
// file: Cargo.toml
[package]
name = "ferris_fixed_step"
version = "0.1.0"
edition = "2021"

[dependencies]
macroquad = "=0.4.16"
// file: src/main.rs
use macroquad::prelude::*;
mod clock;
use clock::count_steps;

#[macroquad::main("Capybara Fixed Steps")]
async fn main() {
    let mut spare = 0;
    let mut steps_walked = 0;
    loop {
        let elapsed = (get_frame_time() * 1_000_000.0).round() as u64;
        for _ in 0..count_steps(&mut spare, elapsed) {
            steps_walked += 1;
        }

        let lane_width = (screen_width() - 24.0).max(1.0);
        let x = steps_walked as f32 % lane_width;
        clear_background(SKYBLUE);
        draw_rectangle(0.0, 90.0, screen_width(), 12.0, DARKGREEN);
        draw_rectangle(x, 72.0, 24.0, 18.0, BROWN);
        draw_circle(x + 16.0, 72.0, 4.0, ORANGE);
        draw_text(&format!("Steps: {steps_walked}"), 12.0, 32.0, 24.0, BLACK);
        next_frame().await;
    }
}
// file: src/clock.rs
pub fn count_steps(spare: &mut u64, elapsed: u64) -> u64 {
    *spare += elapsed.min(100_000);
    let mut steps = 0;
    while *spare >= 10_000 {
        *spare -= 10_000;
        steps += 1;
    }
    steps
}
```

畫面上的步數是所有更新的總和。角色走到畫面右邊時，`%` 用餘數把畫的位置折回左邊。可在不同更新頻率的螢幕上觀察步數，順暢時每秒約增加 100 步。畫面可能有些幀停在原處，有些幀一下跨兩格。

---

## 自己試試

補完 `clock.rs` 的 `count_steps`。它用可修改的參考保存餘量，回傳這一幀可做的步數。所有輸入都用微秒，進入函式時餘量小於 10,000。單幀最多計入 100,000 微秒，扣完後還不足一步的時間要留著。

每一步若走 1 單位，更新次數也就是走了幾個單位。比一比總共 37 毫秒分成一幀，或拆成 7、18、12 毫秒時的位置和餘量。按 **Ctrl+R** 檢查。

```exercise
fn count_steps(spare: &mut u64, elapsed: u64) -> u64 {
    todo!()
}
```

```check
fn walk(frames: &[u64]) -> (u64, u64) {
    let mut spare = 0;
    let mut position = 0;
    for &elapsed in frames {
        position += count_steps(&mut spare, elapsed);
    }
    (position, spare)
}

fn main() {
    assert_eq!(walk(&[7_000]), (0, 7_000));
    assert_eq!(walk(&[7_000, 18_000]), (2, 5_000));
    assert_eq!(walk(&[7_000, 18_000, 5_000]), (3, 0));
    assert_eq!(walk(&[37_000]), (3, 7_000));
    assert_eq!(walk(&[7_000, 18_000, 12_000]), (3, 7_000));
    assert_eq!(walk(&[4_000, 2_000_000]), (10, 4_000));
}
```

```solution
fn count_steps(spare: &mut u64, elapsed: u64) -> u64 {
    *spare += elapsed.min(100_000);
    let mut steps = 0;
    while *spare >= 10_000 {
        *spare -= 10_000;
        steps += 1;
    }
    steps
}
```
