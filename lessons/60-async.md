## 把要等待的步驟寫成一份工作

卡比巴拉想看溫泉關的清單。取得清單可能要等，但等待期間可以更新成就畫面。第 58 課用通道試收訊息，這一課讓工作本身能說「這次還沒好」。

Rust 在 `fn` 前加上 `async`，呼叫時會先交回一個實作 **`Future`** 的值，代表一份可被推動的工作。這時函式裡的步驟還沒開始。負責安排並推動這些工作的程式叫**執行器**。

執行器呼叫 `poll`（輪詢）讓工作往前做一段。工作用 `Poll::Ready(結果)` 表示完成，或用 `Poll::Pending` 表示還沒完成。工作在推動時可以取得通知執行器的工具，稱為 `Waker`。例如資料到達時，通知執行器這份工作可以再試一次。

---

## 做到 .await 時，先問結果準備好了嗎

在 `async` 函式裡寫 `工作.await`，會推動那份工作。若它已經完成，取出結果繼續做；若它報告 `Pending`，目前這份工作也暫停，把執行機會交回執行器。下次推動時會從這次的等待接著做。

> ⚠️ 直覺陷阱
>
> `async` 自己不會開執行緒。若在工作裡連續算一大批圖片，中途沒有交回執行機會，同一條執行緒上的其他工作就得等它算完。可讓出執行機會的等待和持續使用處理器的計算，需要不同安排。

---

## 手動推動溫泉關清單

這裡用 `Cell` 放一個準備旗標。它讓同一條執行緒上的程式能用 `get()` 讀取、用 `set()` 改值，即使其他地方已持有共享參考。標準函式庫的 `poll_fn` 把「每次輪詢要做什麼」的閉包包成一個 `Future`。

`Box::pin` 把工作放進盒子並固定位置，讓它暫停和繼續時都留在原處。用 `as_mut()` 取得可推動它的借用。輪詢時的 `Context` 提供通知工具。這個示範用不會送出通知的 `Waker::noop()`，由主程式在資料就緒時手動再推動一次。

按 **Ctrl+R**，看看哪一行印出後才進入 `load_list`，還沒完成時主程式又做了什麼。

```rust
use std::cell::Cell;
use std::future::{Future, poll_fn};
use std::task::{Context, Poll, Waker};

async fn load_list(ready: &Cell<bool>) -> &'static str {
    println!("開始載入");
    poll_fn(|_| {
        if ready.get() {
            Poll::Ready("溫泉關清單")
        } else {
            Poll::Pending
        }
    }).await
}

fn main() {
    let ready = Cell::new(false);
    let mut work = Box::pin(load_list(&ready));
    let mut context = Context::from_waker(Waker::noop());
    println!("已建立工作");
    assert_eq!(work.as_mut().poll(&mut context), Poll::Pending);

    println!("等待期間更新成就畫面");
    ready.set(true);
    assert_eq!(
        work.as_mut().poll(&mut context),
        Poll::Ready("溫泉關清單"),
    );
    println!("已收到清單");
}
```

上例用兩次明確的輪詢展示暫停與繼續。在真的執行器上，回傳 `Pending` 的工作要能在有進展時發出通知，執行器據此安排重試。這份只使用標準函式庫的示範由主程式安排重試時機。

---

## 自己試試

完成 `show_achievement`。執行時把共用計數加一，再回傳傳入的成就名稱。保留函式前的 `async`。檢查程式會先建立兩份工作，確認輪詢前沒有增加計數，再分別推動它們。這兩份短工作不必等資料，因此第一次輪詢就能完成。按 **Ctrl+R** 檢查。

```exercise
use std::cell::Cell;

async fn show_achievement<'a>(shown: &Cell<u32>, name: &'a str) -> &'a str {
    todo!()
}
```

```check
use std::future::Future;
use std::task::{Context, Poll, Waker};

fn main() {
    let shown = Cell::new(4);
    let mut first = Box::pin(show_achievement(&shown, "泡湯初體驗"));
    let mut second = Box::pin(show_achievement(&shown, "橘頂散步"));
    let mut context = Context::from_waker(Waker::noop());

    assert_eq!(shown.get(), 4);
    assert_eq!(second.as_mut().poll(&mut context), Poll::Ready("橘頂散步"));
    assert_eq!(shown.get(), 5);
    assert_eq!(first.as_mut().poll(&mut context), Poll::Ready("泡湯初體驗"));
    assert_eq!(shown.get(), 6);
}
```

```solution
use std::cell::Cell;

async fn show_achievement<'a>(shown: &Cell<u32>, name: &'a str) -> &'a str {
    shown.set(shown.get() + 1);
    name
}
```

在自己的 Cargo 專案放入上頁的 `load_list`。建立兩份清單工作，讓各自的旗標先後變成 `true`，驗證其中一份仍在等的時候，另一份可以完成。
