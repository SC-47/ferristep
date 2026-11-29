## 每一輪都讓角色往前

遊戲會反覆讀玩家輸入、更新角色等狀態，再準備畫面。這樣的重複步驟叫**遊戲迴圈**。一輪準備的畫面叫一**幀**。溫泉關的背景還在載入時，先顯示一張替代畫面，讓卡比巴拉繼續走。

| 一輪的步驟 | 文字版遊戲怎麼做 |
| --- | --- |
| 讀輸入 | 取出這一輪要走的步數 |
| 更新狀態 | 改角色位置，試收少量載入訊息 |
| 準備畫面 | 印出位置與目前的背景名稱 |

每輪用第 58 課的 `try_recv` 試收。載入成功就換背景，載入失敗就保留替代畫面並顯示原因。暫時沒有結果時，下輪可以再問。收到通道已斷開時，可以把那些背景工作標成已結束。

> ⚠️ 直覺陷阱
>
> 如果等到拿到背景才更新角色，輸入就可能一整段時間都沒反應。如果每輪堅持把通道清空，碰上很多訊息時也會拖長一幀。每輪先訂好處理上限，例如一則，剩下的留給之後的幀。

---

## 背景還沒到，卡比巴拉照樣走

下方在第二幀送入背景名稱，模擬背景載入此時完成。按 **Ctrl+R**，看第一幀位置和替代畫面，再看背景何時換上。

```rust
use std::sync::mpsc;

fn main() {
    let (tx, rx) = mpsc::channel();
    let mut x = 0;
    let mut scenery = "草席底圖";
    let steps = [1, 1, 0];

    for (frame, step) in steps.into_iter().enumerate() {
        if frame == 1 {
            tx.send("橘香溫泉").unwrap();
        }

        x += step;
        if let Ok(loaded) = rx.try_recv() {
            scenery = loaded;
        }
        println!("第 {} 幀：位置 {x}，背景 {scenery}", frame + 1);
    }
}
```

固定在第二幀送訊息，能重現「還沒到」與「已載入」的畫面。接到真正的背景執行緒後，仍用同一段更新程式，讓送出端在工作完成時交回結果。

---

## 自己試試

完成 `tick`，也就是進行一輪更新。每次先把 `step` 加到位置，再試收最多一則訊息。收到成功結果就設定 `Scenery::Ready`。收到失敗結果就設定 `Scenery::Fallback` 並保留原因，畫面仍可用草席底圖。沒有收到訊息時保留目前的背景狀態。按 **Ctrl+R** 檢查。

```exercise
use std::sync::mpsc::Receiver;

#[derive(Debug, PartialEq)]
enum Scenery {
    Loading,
    Ready(String),
    Fallback(String),
}

struct Game {
    x: i32,
    scenery: Scenery,
}

fn tick(game: &mut Game, step: i32, rx: &Receiver<Result<String, String>>) {
    todo!()
}
```

```check
fn main() {
    let (tx, rx) = std::sync::mpsc::channel();
    let mut game = Game { x: 0, scenery: Scenery::Loading };

    tick(&mut game, 2, &rx);
    assert_eq!(game.x, 2);
    assert_eq!(game.scenery, Scenery::Loading);

    tx.send(Err(String::from("缺少背景"))).unwrap();
    tx.send(Ok(String::from("橘香溫泉"))).unwrap();
    tick(&mut game, -1, &rx);
    assert_eq!(game.x, 1);
    assert_eq!(game.scenery, Scenery::Fallback(String::from("缺少背景")));
    tick(&mut game, 3, &rx);
    assert_eq!(game.x, 4);
    assert_eq!(game.scenery, Scenery::Ready(String::from("橘香溫泉")));

    drop(tx);
    tick(&mut game, 1, &rx);
    assert_eq!(game.x, 5);
    assert_eq!(game.scenery, Scenery::Ready(String::from("橘香溫泉")));
}
```

```solution
use std::sync::mpsc::Receiver;

#[derive(Debug, PartialEq)]
enum Scenery {
    Loading,
    Ready(String),
    Fallback(String),
}

struct Game {
    x: i32,
    scenery: Scenery,
}

fn tick(game: &mut Game, step: i32, rx: &Receiver<Result<String, String>>) {
    game.x += step;
    if let Ok(report) = rx.try_recv() {
        game.scenery = match report {
            Ok(name) => Scenery::Ready(name),
            Err(reason) => Scenery::Fallback(reason),
        };
    }
}
```

在自己的 Cargo 專案把這輪更新接上第 58 課的接收端。先用固定的步數與訊息跑文字版，印出位置和畫面。再把送出端交給背景工作，試著在資源完成前後移動角色。
