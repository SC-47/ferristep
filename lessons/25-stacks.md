## 先收掉最後打開的標記

你的橫向捲軸遊戲要顯示卡比巴拉的台詞。編輯對話時，用括號當格式標記，例如 `(來泡[暖呼呼]的湯吧)`。小括號標整段台詞，方括號標其中要強調的文字。**巢狀**就是一組標記完全放在另一組裡。先閉合裡面的方括號，才能閉合外面的小括號。

把待配對的左括號依序放到 `Vec` 尾端，每次只能取最後放入的那個。這種整理資料的方法叫**堆疊**，取用順序叫**後進先出**。它和第 08 課的記憶體區域同名，這一課用它描述資料進出的規則。用 `push` 加到尾端，用 `pop()` 從尾端取出，空時會得到 `None`。

> ⚠️ 直覺陷阱
>
> `([)]` 的左右括號各有兩個，卻在遇到 `)` 時出錯。最近打開的是 `[`，所以接下來要先看到 `]`。若先放先取，就會先拿出期待的 `)`，把這個交錯誤判成合法。

---

## 每看到一個右括號就核對

[LeetCode 20 · Valid Parentheses](https://leetcode.com/problems/valid-parentheses/) 把輸入限為三種左右括號，問整串能否按種類與開閉順序配對。遊戲版還會遇到台詞文字，所以略過括號以外的字元。下方遇到左括號，就把**期待的右括號**放進堆疊。遇到右括號，從尾端取出一個，確認兩者相同。

用 `([{}])` 走一次。表內尾端在右。

| 讀到 | 動作 | 剩下待等 |
| --- | --- | --- |
| `(` | 放入 `)` | `)` |
| `[` | 放入 `]` | `)]` |
| `{` | 放入 `}` | `)]}` |
| `}` | 取出 `}`，符合 | `)]` |
| `]` | 取出 `]`，符合 | `)` |
| `)` | 取出 `)`，符合 | 空 |

在 `match` 中用 `|` 把三種右括號合在同一條分支。清單的 `is_empty()` 在空時回傳 `true`，可用來抓出讀完仍未閉合的標記。

```rust
fn tags_match(dialogue: &str) -> bool {
    let mut pending = Vec::new();
    for ch in dialogue.chars() {
        match ch {
            '(' => pending.push(')'),
            '[' => pending.push(']'),
            '{' => pending.push('}'),
            ')' | ']' | '}' => {
                if pending.pop() != Some(ch) {
                    return false;
                }
            }
            _ => {}
        }
    }
    pending.is_empty()
}

fn main() {
    assert_eq!(tags_match("(來泡[暖呼呼]的湯吧)"), true);
    assert_eq!(tags_match("([)]"), false);
    println!("{}", tags_match("([{}])"));
}
```

時間 `O(n)`，每個字元最多處理一次。存量最多是同時打開的括號數，可能接近 `n`，最壞額外空間 `O(n)`。

---

## 自己試試

完成 `tags_match`。台詞可以套三種括號，其他字元略過。配對時要核對種類，讀完也要檢查堆疊是否空了。按 **Ctrl+R** 檢查巢狀、交錯、漏左或右標記和沒有標記的台詞。

```exercise
fn tags_match(dialogue: &str) -> bool {
    todo!()
}
```

```check
fn main() {
    assert_eq!(tags_match(""), true);
    assert_eq!(tags_match("卡比巴拉來泡湯"), true);
    assert_eq!(tags_match("(來泡[暖呼呼{一起來}]的湯吧)"), true);
    assert_eq!(tags_match("[]{}()"), true);
    assert_eq!(tags_match("([)]"), false);
    assert_eq!(tags_match("([}])"), false);
    assert_eq!(tags_match("等]"), false);
    assert_eq!(tags_match("(等等"), false);
}
```

```solution
fn tags_match(dialogue: &str) -> bool {
    let mut pending = Vec::new();
    for ch in dialogue.chars() {
        match ch {
            '(' => pending.push(')'),
            '[' => pending.push(']'),
            '{' => pending.push('}'),
            ')' | ']' | '}' => {
                if pending.pop() != Some(ch) {
                    return false;
                }
            }
            _ => {}
        }
    }
    pending.is_empty()
}
```

[LeetCode 150 · Evaluate Reverse Polish Notation](https://leetcode.com/problems/evaluate-reverse-polish-notation/) 把運算符號放在兩個數後面，例如 `8 3 -`。看到符號就依序取出右邊的 3 和左邊的 8；用第 16 課的文字轉整數讀數字。[LeetCode 155 · Min Stack](https://leetcode.com/problems/min-stack/) 還要隨時取到最小值。想想放入一個值時，能否順便在這一格記下當時的最小值？
