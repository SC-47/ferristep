## 第 8 部｜選一條路線做作品

你可以走遊戲路線，做一款可玩的橫向捲軸，也可以走資料分析路線，做一份用同樣資料就能重跑的分析。想做兩條路線，可以先做遊戲，留下測試紀錄，再拿到資料路線分析。

這裡是遊戲路線。本課要能開視窗、指出哪一行交出畫面，並說出角色往右或往下時哪個數字會增加。先想起第 43 課用 Cargo 加套件、第 60 課的 `.await`，以及第 61 課一直重複的更新流程。

macroquad 是替 Rust 程式開視窗、讀輸入和畫圖的套件。按 Ferris Step 裡的「執行」，會開一個獨立的遊戲視窗。第一次下載套件可能需要網路。可以關閉遊戲視窗，也可以切回 Ferris Step 按上方的「停止」。在 Ferris Step 外，把範例的檔案按路徑放進同一個 Cargo 專案，再在專案目錄執行 `cargo run`。後面的遊戲範例也用這個方法。遊戲路線的目標是讓同一套規則能在 Linux、macOS 和 Windows 上使用，Ferris Step 本身在 Linux 執行。

---

## 每一幀先更新，再畫圖

螢幕顯示的一張完整畫面叫作**一幀**。迴圈的一輪先改角色的位置，再清掉上一張畫面的內容並重畫，最後用 `next_frame().await` 交出這一幀，等到下一幀再接著做。

畫面的左上角是 `(0, 0)`。往右，橫向座標 `x` 增加。往下，縱向座標 `y` 增加。`draw_rectangle(x, y, 寬, 高, 顏色)` 從指定的左上角畫出一塊矩形。

> ⚠️ 直覺陷阱
>
> 呼叫一次 `draw_rectangle` 只會畫在這一幀。要讓卡比巴拉動起來，下一輪還要改位置，再用新的位置畫一次。往上走時要減少 `y`。

在檔案選單切到 `src/main.rs`。`use macroquad::prelude::*` 帶入常用的繪圖函式和顏色。`#[macroquad::main(...)]` 告訴套件用指定的標題開窗，並負責推進底下的 `async fn main`。

```cargo window
// file: Cargo.toml
[package]
name = "ferris_first_window"
version = "0.1.0"
edition = "2021"

[dependencies]
macroquad = "=0.4.16"
// file: src/main.rs
use macroquad::prelude::*;
mod position;
use position::next_position;

#[macroquad::main("Capybara Hot Spring")]
async fn main() {
    let mut position = (20.0, 60.0);
    println!("Hot spring window opened.");
    loop {
        position = next_position(position, (1.0, 0.0));
        let right_edge = (screen_width() - 24.0).max(0.0);
        if position.0 > right_edge {
            position.0 = 0.0;
        }

        clear_background(SKYBLUE);
        draw_rectangle(0.0, 78.0, screen_width(), 12.0, DARKGREEN);
        draw_rectangle(position.0, position.1, 24.0, 18.0, BROWN);
        draw_circle(position.0 + 16.0, position.1, 4.0, ORANGE);
        next_frame().await;
    }
}
// file: src/position.rs
pub fn next_position((x, y): (f32, f32), (dx, dy): (f32, f32)) -> (f32, f32) {
    (x + dx, y + dy)
}
```

橘子跟著方塊往右，到視窗邊緣後從左邊重來。`screen_width()` 讀出當下的視窗寬度，`.max(0.0)` 取兩數中較大的值，讓右邊界最少是 0。試著拉寬視窗，看看地板和回到左邊的時機各有什麼變化。下一課會調整「每畫一幀就走一步」的做法。

---

## 自己試試

補上範例 `position.rs` 的位置函式。在第一組數字放目前的 `(x, y)`，第二組放這一輪的變化量 `(dx, dy)`。例如 `(20.0, 60.0)` 往左 3、往上 5，下一個位置就是 `(17.0, 55.0)`。這個函式只算座標，回到左邊的規則留在遊戲迴圈。按 **Ctrl+R** 檢查。

```exercise
fn next_position((x, y): (f32, f32), (dx, dy): (f32, f32)) -> (f32, f32) {
    todo!()
}
```

```check
fn main() {
    assert_eq!(next_position((20.0, 60.0), (1.0, 0.0)), (21.0, 60.0));
    assert_eq!(next_position((20.0, 60.0), (-3.0, -5.0)), (17.0, 55.0));
    assert_eq!(next_position((0.0, 0.0), (0.0, 3.0)), (0.0, 3.0));
    assert_eq!(next_position((0.0, 0.0), (-1.0, 0.0)), (-1.0, 0.0));
}
```

```solution
fn next_position((x, y): (f32, f32), (dx, dy): (f32, f32)) -> (f32, f32) {
    (x + dx, y + dy)
}
```
