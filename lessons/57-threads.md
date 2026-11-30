## 讓另一條執行流程檢查資源

第 7 部要讓卡比巴拉一邊走路，一邊準備下一關的資源。**資源**是遊戲要使用的資料，例如溫泉關的背景圖片、走路的聲音、橘燈甘蔗劍的外觀圖。這一課先把檢查資源大小的工作交出去。

程式從 `main` 開始時，這條執行流程稱為**主執行緒**。**執行緒**是電腦可以個別安排執行的一串步驟。同一個程式可以有多條執行緒。電腦可以讓它們輪流往前，也可能讓它們在不同的處理器核心上同時往前。

`thread::spawn` 接收一個第 19 課用過的閉包，讓新執行緒執行裡面的步驟。呼叫後，主執行緒可以往下做手邊的事。它會拿到一個代表新執行緒的值，可以對它呼叫 `join()`。如果對方還在工作，`join()` 會讓呼叫端等到工作結束，然後用 `Result` 回報閉包的回傳值，或回報執行緒因 panic 而提早中止。

---

## 把大小檢查的資料交出去

新執行緒可能比建立它的區塊活得更久。若閉包只借用區塊內的清單，清單可能先被收回。用 `move` 讓閉包接手 `Vec`，新執行緒便能用自己的清單。回想第 09 課，原本的變數交出清單後就不能再用它。

下面用小清單代替兩份資源，各元素代表一段的大小。兩次 `spawn` 都做完，才用 `join` 收回結果。這裡用 `expect` 讓出錯時顯示哪份檢查中止。按 **Ctrl+R** 看兩份回報。

```rust
use std::thread;

fn main() {
    let scenery = vec![4, 6];
    let look = vec![2, 3, 1];

    let scenery_job = thread::spawn(move || scenery.iter().sum::<usize>());
    let look_job = thread::spawn(move || look.iter().sum::<usize>());

    let scenery_size = scenery_job.join().expect("背景檢查中止");
    let look_size = look_job.join().expect("外觀檢查中止");
    println!("溫泉背景：{scenery_size} 格");
    println!("橘燈甘蔗劍外觀：{look_size} 格");
}
```

> ⚠️ 直覺陷阱
>
> 先開的工作可能最後才做完。這裡的輸出總是背景在前，因為只有主執行緒負責印，而且收齊兩份結果才印。在遊戲更新途中呼叫 `join()`，也可能讓畫面等到工作結束。

---

## 自己試試

完成 `check_sizes`。用兩次 `thread::spawn` 分別加總背景與外觀清單，把各自的清單交給閉包。兩份工作都啟動後，用 `join()` 收齊結果，再依「背景、外觀」順序回傳一對大小。空清單的總和是 0。按 **Ctrl+R** 檢查。

```exercise
use std::thread;

fn check_sizes(scenery: Vec<usize>, look: Vec<usize>) -> (usize, usize) {
    todo!()
}
```

```check
fn main() {
    assert_eq!(check_sizes(vec![4, 6], vec![2, 3, 1]), (10, 6));
    assert_eq!(check_sizes(vec![], vec![9]), (0, 9));
    assert_eq!(check_sizes(vec![8, 5], vec![]), (13, 0));
}
```

```solution
use std::thread;

fn check_sizes(scenery: Vec<usize>, look: Vec<usize>) -> (usize, usize) {
    let scenery_job = thread::spawn(move || scenery.iter().sum::<usize>());
    let look_job = thread::spawn(move || look.iter().sum::<usize>());
    (scenery_job.join().unwrap(), look_job.join().unwrap())
}
```

在自己的 Cargo 專案把檢查放進載入資源的模組。讓工作用 `Result` 回傳大小或「缺少資源」，用 `cargo test` 分別餵入一份存在和一份不存在的資料。這時 `join()` 成功表示執行緒正常結束，閉包交回的 `Result` 才說明檢查有沒有成功。
