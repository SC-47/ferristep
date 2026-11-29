## 每天只換掉一筆收盤價

卡比巴拉在溫泉商店旁看股價。最近的收盤價是 `[6, 9, 12, 3, 6]`。要知道近三天平均多少，先看前三筆。往後一天，看的仍是三筆，剛好移出 6、移入 3。取出連續一段來觀察，這段叫**視窗**。視窗隨資料往前移，就是**滑動視窗**。

| 視窗 | 加減 | 總和 | 平均 |
| --- | --- | --- | --- |
| 6、9、12 | 先加前三筆 | 27 | 9 |
| 9、12、3 | 加 3，扣 6 | 24 | 8 |
| 12、3、6 | 加 6，扣 9 | 21 | 7 |

先用比 `i64` 更寬的整數 `i128` 保存總和，最後轉成第 03 課能存小數的 `f64` 再除。視窗滿之前只加，右索引到 `days` 時才有第一筆要扣。

```rust
fn moving_average(prices: &[i32], days: usize) -> Vec<f64> {
    if days == 0 || days > prices.len() {
        return vec![];
    }
    let mut averages = Vec::new();
    let mut total = 0i128;
    for right in 0..prices.len() {
        total += i128::from(prices[right]);
        if right >= days {
            total -= i128::from(prices[right - days]);
        }
        if right + 1 >= days {
            averages.push(total as f64 / days as f64);
        }
    }
    averages
}

fn main() {
    println!("{:?}", moving_average(&[6, 9, 12, 3, 6], 3));
    assert_eq!(moving_average(&[2, 3], 2), vec![2.5]);
}
```

平均值可能經過小數近似。每筆最多加一次、扣一次，時間 `O(n)`。回傳清單另計，額外只留固定幾個數字，是 `O(1)`。

> ⚠️ 直覺陷阱
>
> 每天都重加最近三天，結果也會對，但如果看的是最近 100 天，就會每天重加 100 筆。總和能用加一筆、扣一筆更新。[LeetCode 239 · Sliding Window Maximum](https://leetcode.com/problems/sliding-window-maximum/) 問的卻是每個視窗的最大值，舊最大值離開時，光靠加減算不出新最大值。先用小例子每窗重找一次，第 30 課再回來改進。

---

## 材料重複時，左邊縮到乾淨

在你的橫向捲軸遊戲裡，卡比巴拉想知道自己最久連續撿了幾種不同材料。把草、石、橘分別記成 `g`、`s`、`o`。紀錄 `gsso` 中，第二個 `s` 加進來時，左邊只移過 `g` 仍有兩個 `s`，還得再移過第一個 `s`。右邊每次加一筆，左邊可以移零次、一次或多次。這是長度可變的視窗。

[LeetCode 3 · Longest Substring Without Repeating Characters](https://leetcode.com/problems/longest-substring-without-repeating-characters/) 也問最長能取多少個相鄰且互不重複的字元。先用第 18 課的 `HashMap` 記窗內各種字元的次數。加入一個字元只會讓它自己出現重複，所以持續從左邊扣次數，等這個字元只剩一次再記錄最長長度。

| 加入 | 左邊移出 | 窗內 | 最長 |
| --- | --- | --- | --- |
| g | — | g | 1 |
| s | — | gs | 2 |
| s | g、s | s | 2 |
| o | — | so | 2 |

---

## 用左右索引追蹤字元

以下用第 11 課的 **ASCII** 小例子，每個字元恰好是一個位元組。`as_bytes()` 借看字串的位元組切片。按 Unicode 字元比較時，先用 `text.chars().collect()` 收成 `Vec<char>`，接著用字元的索引走相同步驟。例如「草」是單一字元，但有多個位元組。用 `counts[&item]` 讀出鍵已存在的格子。程式先加過這一格才查。

```rust
use std::collections::HashMap;

fn longest_unique_ascii(text: &str) -> usize {
    let items = text.as_bytes();
    let mut counts = HashMap::new();
    let mut left = 0;
    let mut best = 0;
    for (right, item) in items.iter().enumerate() {
        let item = *item;
        *counts.entry(item).or_insert(0) += 1;
        while counts[&item] > 1 {
            let old = items[left];
            *counts.entry(old).or_insert(0) -= 1;
            left += 1;
        }
        let length = right - left + 1;
        if length > best {
            best = length;
        }
    }
    best
}

fn main() {
    assert_eq!(longest_unique_ascii("gsso"), 2);
    println!("{}", longest_unique_ascii("gssog"));
}
```

左右位置都只往前，每個值最多進、出視窗各一次，所以總時間預期是 `O(n)`。表保留走過的 `d` 種字元，即使用完一種也會留 0，額外空間 `O(d)`。Unicode 版本的字元清單另用 `O(n)` 空間。

試著把窗內次數用到 [LeetCode 567 · Permutation in String](https://leetcode.com/problems/permutation-in-string/)。視窗長度固定成第一串的長度，問第二串裡有沒有某窗和第一串的字元次數完全相同。[LeetCode 121 · Best Time to Buy and Sell Stock](https://leetcode.com/problems/best-time-to-buy-and-sell-stock/) 只有一買一賣，先買再賣。走到每個可能的賣出日，用「前面到目前為止的最低價」算利潤，再更新最低價。記住各天中最大的利潤，若一直無法賺錢就回傳 0。用 `[6, 9, 3, 8]` 試試，賣價 8 應該和哪個買價相比？

---

## 自己試試｜移動平均

完成固定長度的 `moving_average`。遇到 0 天或資料不足就回傳空清單。每次移動時更新總和，平均仍用 `f64`。按 **Ctrl+R** 檢查首窗、舊值離開和只剩一窗的情形。

```exercise
fn moving_average(prices: &[i32], days: usize) -> Vec<f64> {
    todo!()
}
```

```check
fn main() {
    assert_eq!(moving_average(&[6, 9, 12, 3, 6], 3), vec![9.0, 8.0, 7.0]);
    assert_eq!(moving_average(&[2, 3], 2), vec![2.5]);
    assert_eq!(moving_average(&[9, 2], 1), vec![9.0, 2.0]);
    assert_eq!(moving_average(&[], 1), Vec::<f64>::new());
    assert_eq!(moving_average(&[1, 2], 3), Vec::<f64>::new());
    assert_eq!(moving_average(&[1], 0), Vec::<f64>::new());
}
```

```solution
fn moving_average(prices: &[i32], days: usize) -> Vec<f64> {
    if days == 0 || days > prices.len() {
        return vec![];
    }
    let mut averages = Vec::new();
    let mut total = 0i128;
    for right in 0..prices.len() {
        total += i128::from(prices[right]);
        if right >= days {
            total -= i128::from(prices[right - days]);
        }
        if right + 1 >= days {
            averages.push(total as f64 / days as f64);
        }
    }
    averages
}
```

---

## 自己試試

算出最長不重複拾取的材料段。這次材料代號可以是「草」或「石」，`items` 已經按字元收成清單。每步先把右端加進來，再持續從左扣掉，直到新材料不重複，最後才更新最長長度。按 **Ctrl+R** 檢查空字串、連續重複和多次縮窗的資料。

```exercise
use std::collections::HashMap;

fn longest_unique(text: &str) -> usize {
    let items: Vec<char> = text.chars().collect();
    todo!()
}
```

```check
fn main() {
    assert_eq!(longest_unique(""), 0);
    assert_eq!(longest_unique("草"), 1);
    assert_eq!(longest_unique("草草草"), 1);
    assert_eq!(longest_unique("草石石橘"), 2);
    assert_eq!(longest_unique("草石石橘草"), 3);
    assert_eq!(longest_unique("草石橘石草葉"), 4);
    assert_eq!(longest_unique("草石橘草"), 3);
}
```

```solution
use std::collections::HashMap;

fn longest_unique(text: &str) -> usize {
    let items: Vec<char> = text.chars().collect();
    let mut counts = HashMap::new();
    let mut left = 0;
    let mut best = 0;
    for (right, item) in items.iter().enumerate() {
        let item = *item;
        *counts.entry(item).or_insert(0) += 1;
        while counts[&item] > 1 {
            let old = items[left];
            *counts.entry(old).or_insert(0) -= 1;
            left += 1;
        }
        let length = right - left + 1;
        if length > best {
            best = length;
        }
    }
    best
}
```
