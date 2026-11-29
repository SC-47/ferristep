## 換關卡後，分得出哪一份結果該用

卡比巴拉先往橘香溫泉，等背景時又轉去嫩草坡。溫泉可能最後才傳來結果。每次載入都給一個新的**請求編號**，工作回報時把原來的編號帶回。遊戲只採用和目前請求編號一致的結果。

| 遊戲處於哪一步 | 遊戲要做什麼 |
| --- | --- |
| 開始請求 1，載入橘香溫泉 | 記下 1，先畫草席底圖 |
| 開始請求 2，載入嫩草坡 | 改記 2，先畫嫩草坡的替代畫面 |
| 收到請求 2 的背景 | 接受，換上嫩草坡背景 |
| 收到請求 1 的成功或失敗 | 略過，遊戲繼續顯示嫩草坡 |

> ⚠️ 直覺陷阱
>
> 最後收到的訊息可能來自最早送出的請求。就算玩家離開後立刻回到同一關，兩次請求也要用不同編號。先比編號，再解讀成功或失敗。

---

## 離開時通知背景工作收尾

切關時還在跑的工作可能照常完成。遊戲可以先靠編號略過它的回報。離開遊戲時，則要讓背景工作有機會結束，再用第 57 課的 `join` 等它收好。

下面讓遊戲用 `Command` 送出「檢查資源」或「收工」指令。背景可以用 `recv()` 等指令。它會等到收到訊息或通道斷開，因此只在這條背景執行緒使用。背景做完一次檢查，就用另一條通道送回請求編號與大小。收到 `Stop` 時，排在它前面的工作都已做完。

按 **Ctrl+R**，看遊戲在 `join` 之後取回最後一份回報。可切換到 `src/loader.rs` 看背景怎麼處理指令。

```cargo
// file: Cargo.toml
[package]
name = "hot_spring_loader"
version = "0.1.0"
edition = "2021"
// file: src/main.rs
mod loader;

use loader::Command;
use std::sync::mpsc;
use std::thread;

fn main() {
    let (commands, inbox) = mpsc::channel();
    let (reports, outbox) = mpsc::channel();
    let worker = thread::spawn(move || loader::run(inbox, reports));

    commands.send(Command::Check(1, vec![4, 6])).unwrap();
    commands.send(Command::Stop).unwrap();
    worker.join().expect("載入工作中止");

    let (request, size) = outbox.try_recv().unwrap();
    println!("收工，請求 {request} 已檢查 {size} 格");
    assert_eq!(outbox.try_recv(), Err(mpsc::TryRecvError::Disconnected));
}
// file: src/loader.rs
use std::sync::mpsc::{Receiver, Sender};

pub enum Command {
    Check(u32, Vec<usize>),
    Stop,
}

pub fn run(inbox: Receiver<Command>, reports: Sender<(u32, usize)>) {
    while let Ok(command) = inbox.recv() {
        match command {
            Command::Check(request, parts) => {
                let size = parts.iter().sum::<usize>();
                if reports.send((request, size)).is_err() {
                    break;
                }
            }
            Command::Stop => break,
        }
    }
}
```

這種通知要等工作主動讀取。如果單份工作很長，可以拆成短步驟，在步驟之間用另一條通道試收停止通知。畫面還要繼續更新時，先讓迴圈繼續跑，等到離開更新迴圈再 `join`。

---

## 自己試試

完成 `apply_report`。收到的 `Message` 帶有請求編號與載入結果。編號和目前的 `request` 不同時，維持原狀。相同時，成功就換上收到的背景，失敗就保留原因，讓畫面使用替代背景。切關時重設畫面的步驟由呼叫者負責。按 **Ctrl+R** 檢查。

```exercise
#[derive(Debug, PartialEq)]
enum Scenery {
    Loading,
    Ready(String),
    Fallback(String),
}

struct Level {
    request: u32,
    scenery: Scenery,
}

struct Message {
    request: u32,
    result: Result<String, String>,
}

fn apply_report(level: &mut Level, message: Message) {
    todo!()
}
```

```check
fn main() {
    let mut level = Level { request: 2, scenery: Scenery::Loading };
    apply_report(&mut level, Message {
        request: 1,
        result: Ok(String::from("橘香溫泉")),
    });
    assert_eq!(level.scenery, Scenery::Loading);

    apply_report(&mut level, Message {
        request: 2,
        result: Ok(String::from("嫩草坡")),
    });
    apply_report(&mut level, Message {
        request: 1,
        result: Err(String::from("溫泉背景缺檔")),
    });
    assert_eq!(level.scenery, Scenery::Ready(String::from("嫩草坡")));

    level.request = 3;
    level.scenery = Scenery::Loading;
    apply_report(&mut level, Message {
        request: 3,
        result: Err(String::from("溫泉背景缺檔")),
    });
    assert_eq!(level.scenery, Scenery::Fallback(String::from("溫泉背景缺檔")));
}
```

```solution
#[derive(Debug, PartialEq)]
enum Scenery {
    Loading,
    Ready(String),
    Fallback(String),
}

struct Level {
    request: u32,
    scenery: Scenery,
}

struct Message {
    request: u32,
    result: Result<String, String>,
}

fn apply_report(level: &mut Level, message: Message) {
    if message.request == level.request {
        level.scenery = match message.result {
            Ok(name) => Scenery::Ready(name),
            Err(reason) => Scenery::Fallback(reason),
        };
    }
}
```

---

## 專案｜有背景載入的文字版遊戲

在自己的 Cargo 遊戲專案，把第 61 課的 `tick` 和這課的 `apply_report` 接在一起。讓每一輪讀步數、更新位置、試收一則載入結果，再印出位置和背景。切關時換請求編號，把背景狀態設回 `Loading`。

用兩條通道接上背景工作。一條把含請求編號的載入指令送給背景，另一條把帶同樣編號的結果送回遊戲。讓背景依關卡名稱去找資料，可以先用程式裡準備好的字串代替檔案。離開迴圈時送出 `Stop`，再收回執行緒。用 `cargo run` 試玩，再用 `cargo test` 核對以下情況。

- 空通道時，走一步仍能看到位置改變及替代背景。接著放入背景，下一幀可以換上。
- 先放入新關的成功訊息，再放入舊關的失敗訊息。連跑兩幀，兩幀都應該顯示新關。當失敗訊息屬於目前的請求時，應顯示替代背景與原因。
- 驗證收工時，先送一份載入指令，再送 `Stop`。等 `join` 成功後，檢查已收到前一份指令的回報，接著確認回報通道已關閉。背景獨自保管回報送出端，才能在收工後偵測到關閉。

---

## 帶得走的觀念

同樣是載入橘香溫泉，若讀檔工具會讓呼叫者一直等，或解開圖片要連續做許多計算，可以把工作交給背景執行緒，完成後送回結果。如果讀取工具能暫停工作，並在資料可讀時發出通知，就可以用 `async` 表示這段等待，把時間交給同一條執行緒上的其他工作。兩種做法可以配合，例如用 `async` 等資料，再交給另一條執行緒處理耗時的圖片計算。

換到任何語言，都要決定誰保管資料、何時可以改、還在等時誰能繼續做事，以及切關或離開時怎麼處理晚到與失敗的結果。每輪只處理有限訊息和為請求編號的做法，也能用在會更換查詢條件的搜尋畫面。

Rust 用所有權和借用規則檢查誰能使用資料，跨執行緒時再用 `Send` 與 `Sync` 限制哪些值與參考可以交出去。共用修改能用 `Mutex` 排開，等得起的工作能用 `Future` 交給執行器推動。
