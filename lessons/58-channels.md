## 用訊息把結果交回遊戲

第 57 課用 `join()` 等背景工作結束。現在希望工作送來結果時才收，手邊暫時沒有結果，就先更新卡比巴拉的位置。

**通道**是讓程式一處送出資料、另一處取走資料的工具。用 `std::sync::mpsc::channel()` 建立一條通道，會拿到一對值 `(tx, rx)`，分別是送出端和接收端。通道依送入的順序保管還沒取走的訊息。

用 `tx.send(value)` 把值交給通道。例如送走 `String` 時，所有權一起搬走。成功只表示訊息送入通道，接收端可能還沒讀到。接收端已被收回時，`send` 會回傳錯誤。

---

## 先看這一輪能不能收到

`rx.try_recv()` 試著取一則訊息，會立刻交回這次的結果。這裡的訊息本身也是 `Result`，表示載入成敗。先分辨有沒有訊息，再看訊息說了什麼。

| 收到的值 | 遊戲可以做什麼 |
| --- | --- |
| `Ok(Ok(外觀))` | 顯示收到的外觀 |
| `Ok(Err(原因))` | 顯示替代外觀，記下載入錯誤 |
| `Err(TryRecvError::Empty)` | 目前沒有訊息，這一輪先更新角色 |
| `Err(TryRecvError::Disconnected)` | 沒有剩下的訊息，送出端已全數收回 |

> ⚠️ 直覺陷阱
>
> `Empty` 只說現在沒有消息。下一輪還可以再看。即使最後的送出端已收回，通道也會先把排隊的訊息交完，才回報 `Disconnected`。

---

## 背景工作負責送出，主執行緒負責顯示

下面用固定資料代替讀檔。背景送出一份成功結果和一份失敗結果。為了每次執行都能印出同樣的內容，這個示範在工作結束後才接收。實際跑遊戲迴圈時，會每輪試收，第 61 課會把流程接起來。

```rust
use std::sync::mpsc;
use std::thread;

fn main() {
    let (tx, rx) = mpsc::channel::<Result<String, &str>>();
    let job = thread::spawn(move || {
        tx.send(Ok(String::from("橘燈甘蔗劍"))).unwrap();
        tx.send(Err("找不到溫泉背景")).unwrap();
    });

    job.join().expect("載入工作中止");
    for _ in 0..2 {
        match rx.try_recv().unwrap() {
            Ok(look) => println!("外觀：{look}"),
            Err(reason) => println!("載入失敗：{reason}"),
        }
    }
}
```

---

## 自己試試

`read_report` 接收通道的借用，每次只試收一則。起始程式用 `Report` 把幾種結果取好名字。收到成功或失敗的訊息就放進對應的種類。暫時沒訊息回傳 `Waiting`，通道已斷開則回傳 `Closed`。按 **Ctrl+R** 檢查。

檢查會用 `drop(tx)` 主動收回送出端。這樣就能在指定的時刻讓通道斷開。

```exercise
use std::sync::mpsc::{Receiver, TryRecvError};

#[derive(Debug, PartialEq)]
enum Report {
    Loaded(String),
    Failed(String),
    Waiting,
    Closed,
}

fn read_report(rx: &Receiver<Result<String, String>>) -> Report {
    todo!()
}
```

```check
fn main() {
    let (tx, rx) = std::sync::mpsc::channel();
    assert_eq!(read_report(&rx), Report::Waiting);
    tx.send(Ok(String::from("橘燈甘蔗劍"))).unwrap();
    tx.send(Err(String::from("缺少背景"))).unwrap();
    assert_eq!(read_report(&rx), Report::Loaded(String::from("橘燈甘蔗劍")));
    drop(tx);
    assert_eq!(read_report(&rx), Report::Failed(String::from("缺少背景")));
    assert_eq!(read_report(&rx), Report::Closed);
}
```

```solution
use std::sync::mpsc::{Receiver, TryRecvError};

#[derive(Debug, PartialEq)]
enum Report {
    Loaded(String),
    Failed(String),
    Waiting,
    Closed,
}

fn read_report(rx: &Receiver<Result<String, String>>) -> Report {
    match rx.try_recv() {
        Ok(Ok(look)) => Report::Loaded(look),
        Ok(Err(reason)) => Report::Failed(reason),
        Err(TryRecvError::Empty) => Report::Waiting,
        Err(TryRecvError::Disconnected) => Report::Closed,
    }
}
```

在自己的 Cargo 專案，讓第 57 課的成功與失敗結果由背景工作送回。測試接收程式時，先在同一條執行緒放好要測的訊息，再呼叫 `read_report`，就能指定每次試收會看到的情況。
