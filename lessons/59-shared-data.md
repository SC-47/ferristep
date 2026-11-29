## 兩份工作加一，為什麼會少算

兩個載入工作都想更新同一份完成計數。把「加一」拆開看，就是讀出舊值、算出新值、寫回。假設計數從 0 開始，想像兩條執行緒在沒有任何保護時交錯執行。

| 步驟 | 甲 | 乙 | 計數 |
| --- | --- | --- | --- |
| 1 | 讀到 0 | | 0 |
| 2 | | 讀到 0 | 0 |
| 3 | 寫回 1 | | 1 |
| 4 | | 寫回 1 | 1 |

同一處記憶體被不同執行緒存取，其中至少一次是寫入，而且程式沒有安排這些衝突的存取依序發生，就會有**資料競爭**。表格用少算一次說明衝突，實際有資料競爭的程式沒有可依賴的結果。第 10 課的借用規則會拒絕同時借改同一份資料。

---

## 預期編譯失敗：兩條執行緒都想借改

`thread::scope` 在離開它的區塊前會等區塊裡啟動的執行緒結束。用 `scope.spawn` 開工作，就能借用外面的變數。兩項工作仍可能交錯執行，借用規則照樣適用。

兩份借用各交給一條執行緒。按 **Ctrl+R** 看導讀，再找原始診斷的 `E0499`。從 `first` 的第一次借改往下看，第一個閉包還需要它，`second` 就已經想借改同一份資料。

```should_fail
use std::thread;

fn main() {
    let mut loaded = 0;
    let first = &mut loaded;
    let second = &mut loaded;
    thread::scope(|scope| {
        scope.spawn(|| *first += 1);
        scope.spawn(|| *second += 1);
    });
}
```

> ⚠️ 直覺陷阱
>
> 依序寫兩次借用，也可能讓兩份借用的有效範圍重疊。第一份要留給第一條執行緒，第二份就得等它用完。要安全地加兩次，可以用下一頁的鎖把修改排開。

---

## 共用一份計數，輪流改

第 51 課用 trait 描述型別具備的能力。Rust 用 `Send` 表示值可以安全地搬到另一條執行緒，用 `Sync` 表示它的共享參考 `&T` 可以安全地傳到另一條執行緒。例如 `String` 可以交給背景工作，第 54 課的 `Rc` 則只能在同一條執行緒共用，它的保管計數沒有跨執行緒的保護。

`Arc` 是可以跨執行緒共同保管資料的智慧指標。像 `Rc` 一樣，`Arc::clone` 增加一位保管者，仍指向同一份值。要共用可修改的計數，再加上 `Mutex`。**互斥鎖** `Mutex` 讓同一時間只有一個持有者能存取裡面的值。

`lock()` 等到拿到鎖才交回結果。成功時得到的值叫**鎖守衛**，用 `*` 就能存取裡面的計數。守衛收回時會放開鎖。範例用 `expect` 在鎖的前一位持有者因 panic 異常結束時回報問題。

```rust
use std::sync::{Arc, Mutex};
use std::thread;

fn main() {
    let loaded = Arc::new(Mutex::new(0));
    let mut jobs = Vec::new();
    for _ in 0..2 {
        let counter = Arc::clone(&loaded);
        jobs.push(thread::spawn(move || {
            let mut count = counter.lock().expect("計數鎖出錯");
            *count += 1;
        }));
    }
    for job in jobs {
        job.join().expect("載入工作中止");
    }
    println!("完成 {} 份資源", *loaded.lock().unwrap());
}
```

---

## 拿著鎖時，只做必要的事

這兩份工作都只在加一時拿著鎖。若工作甲拿著背景清單的鎖再等外觀清單的鎖，乙剛好反過來，兩邊就可能永遠等下去。這叫**死結**。需要兩把鎖時，可以規定所有工作都按同一順序取得。呼叫 `join` 前也要先放開工作可能需要的鎖。

這份完成計數也可以由主執行緒獨自保管。每次從第 58 課的通道收到成功訊息，就由主執行緒加一。這樣只在一處寫入，計數本身就用不著共用鎖。

---

## 自己試試

每格代表一份資源的載入結果，`true` 表示成功。起始程式已為每格開一條執行緒，也會等所有執行緒結束。請在成功的工作裡取得共用計數的鎖並加一，失敗時略過。最後回傳所有成功的份數。按 **Ctrl+R** 檢查。

```exercise
use std::sync::{Arc, Mutex};
use std::thread;

fn count_loaded(results: Vec<bool>) -> usize {
    let loaded = Arc::new(Mutex::new(0));
    let mut jobs = Vec::new();
    for success in results {
        let counter = Arc::clone(&loaded);
        jobs.push(thread::spawn(move || {
            todo!()
        }));
    }
    for job in jobs {
        job.join().unwrap();
    }
    let total = *loaded.lock().unwrap();
    total
}
```

```check
fn main() {
    assert_eq!(count_loaded(vec![true, false, true, true]), 3);
    assert_eq!(count_loaded(vec![false, false]), 0);
    assert_eq!(count_loaded(vec![]), 0);
    assert_eq!(count_loaded(vec![true; 16]), 16);
}
```

```solution
use std::sync::{Arc, Mutex};
use std::thread;

fn count_loaded(results: Vec<bool>) -> usize {
    let loaded = Arc::new(Mutex::new(0));
    let mut jobs = Vec::new();
    for success in results {
        let counter = Arc::clone(&loaded);
        jobs.push(thread::spawn(move || {
            if success {
                let mut count = counter.lock().unwrap();
                *count += 1;
            }
        }));
    }
    for job in jobs {
        job.join().unwrap();
    }
    let total = *loaded.lock().unwrap();
    total
}
```

在自己的 Cargo 專案，等載入工作結束後，比對共用計數和成功訊息的數目。工作成功與否可以由測試提供，工作完成的先後則由電腦安排。
