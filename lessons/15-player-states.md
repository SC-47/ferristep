## 一個位置只放一種狀態

卡比巴拉穿著溫泉毛巾披風出發，助跑後跳起來。遊戲要在畫面上顯示站立、跳躍、死亡、重生中其中一種情況。用 **列舉** 把能選的情況列在同一個型別裡。Rust 用 `enum` 定義列舉，每種選項叫**變體**。用 `State::Jumping` 表示選了 `State` 裡的 `Jumping`。

變體可以帶額外資料。`Reviving(i32)` 裡的整數在這裡表示還要等幾秒。結構的欄位一起存，列舉的值一次選一個變體。看下面的片段，追蹤每次指定後這格存了什麼。

```
enum State {
    Standing,
    Jumping,
    Dead,
    Reviving(i32),
}

let mut state = State::Standing;
state = State::Jumping;
state = State::Dead;
state = State::Reviving(3);
```

> ⚠️ 直覺陷阱
>
> 四個名字寫在一起，很像四格資料。這裡每次指定會把原狀態換掉。選了 `Reviving(3)` 後，目前的狀態是重生中，附帶 3 秒。

---

## 用 match 讀出倒數

`match` 會拿手上的值依序比對每一個**樣式**。每個分支在 `=>` 左邊寫樣式，右邊寫配對成功後要做的事。配對到第一個符合的分支就執行它。在 `State::Reviving(seconds)` 裡，`seconds` 是給變體內的數字取的名字。

```rust
enum State {
    Standing,
    Jumping,
    Dead,
    Reviving(i32),
}

fn show(state: State) {
    match state {
        State::Standing => println!("站立"),
        State::Jumping => println!("跳躍"),
        State::Dead => println!("死亡"),
        State::Reviving(seconds) => println!("還有 {seconds} 秒重生"),
    }
}

fn main() {
    show(State::Standing);
    show(State::Jumping);
    show(State::Dead);
    show(State::Reviving(3));
}
```

把最後的 3 改成 1。猜猜哪個分支會執行，再按 **Ctrl+R** 核對。這和第 04 課的判斷一樣會選擇分支，這次分支還能讀到重生秒數。

---

## 少寫一種情況會怎樣？

按 **Ctrl+R**。在診斷裡找找哪個變體沒有分支。

```should_fail
enum State {
    Standing,
    Jumping,
    Dead,
    Reviving(i32),
}

fn main() {
    let state = State::Standing;
    match state {
        State::Standing => println!("站立"),
        State::Jumping => println!("跳躍"),
        State::Reviving(seconds) => println!("還有 {seconds} 秒重生"),
    }
}
```

> ⚠️ 直覺陷阱
>
> 這次傳了站立，很容易猜漏掉死亡也能跑。Rust 檢查這個型別的所有可能值。`E0004` 會指出 `State::Dead` 沒有處理。補上它的分支後，四種狀態都有自己的動作。

---

## 自己試試

玩家在存好的重生點開始倒數。完成 `tick`，收到原狀態後交回過了一秒的新狀態。只有重生中的狀態需要改。還有 2 秒以上就減 1 秒，剩下 1 秒或更少就切成站立。其他三種狀態原樣交回。

在檢查裡，`_` 放在樣式的位置可以接住尚未配對的任何值，用它檢查走到意外的分支時會回傳 `false`。

```exercise
enum State {
    Standing,
    Jumping,
    Dead,
    Reviving(i32),
}

fn tick(state: State) -> State {
    todo!()
}
```

```check
fn main() {
    let seconds = match tick(State::Reviving(3)) {
        State::Reviving(seconds) => seconds,
        _ => -1,
    };
    assert_eq!(seconds, 2);
    let standing = match tick(State::Reviving(1)) {
        State::Standing => true,
        _ => false,
    };
    assert_eq!(standing, true);
    let dead = match tick(State::Dead) {
        State::Dead => true,
        _ => false,
    };
    assert_eq!(dead, true);
    let jumping = match tick(State::Jumping) {
        State::Jumping => true,
        _ => false,
    };
    assert_eq!(jumping, true);
    let standing = match tick(State::Standing) {
        State::Standing => true,
        _ => false,
    };
    assert_eq!(standing, true);
}
```

```solution
enum State {
    Standing,
    Jumping,
    Dead,
    Reviving(i32),
}

fn tick(state: State) -> State {
    match state {
        State::Standing => State::Standing,
        State::Jumping => State::Jumping,
        State::Dead => State::Dead,
        State::Reviving(seconds) => {
            if seconds > 1 {
                State::Reviving(seconds - 1)
            } else {
                State::Standing
            }
        }
    }
}
```
