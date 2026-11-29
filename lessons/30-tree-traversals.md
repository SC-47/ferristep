## 對話可以往兩邊分

卡比巴拉在溫泉門口選「泡湯」或「吃草」。走到「泡湯」後還可選「頂橘」。把每句台詞當成第 29 課的節點，一個節點可接好幾個下一站，這樣的分支結構叫**樹**。第一站叫**根**。從根出發，每個後續節點各有一條路能到達。下面每站最多有左、右兩個**子節點**，所以叫**二元樹**。

| 層 | 台詞 | 下一站 |
| --- | --- | --- |
| 1 | 門口 | 左「泡湯」、右「吃草」 |
| 2 | 泡湯 | 右「頂橘」 |
| 2 | 吃草 | 無 |
| 3 | 頂橘 | 無 |

這次對話畫面和程式都要能保留同一筆台詞的把手。`Rc::new(value)` 建立第一個共享所有權的把手，`Rc::clone(&handle)` 再發一個指向同一份資料的把手。最後一個所有者把手收回時，資料才收回。`Rc` 管有幾個所有者。若共用的資料還要能修改，用 `RefCell::new(value)` 包住它。用 `borrow()` 借來讀，用 `borrow_mut()` 借來改。`RefCell` 在程式執行時檢查第 10 課的借用規則。只要讀的借用還在，就不能同時借來改，硬借時程式會出錯停止。先讓讀取的借用在大括號末端結束，再做修改。

`type Link = Option<Rc<RefCell<TreeNode>>>;` 用 `type` 給長型別一個可重用的名字。每個分支可以是 `None`，也可以是另一個節點的共享把手。下面的 `left.clone()` 複製有無的狀態。若有節點，就多一個 `Rc` 把手。

> ⚠️ 直覺陷阱
>
> 給對話畫面一份 `Rc` 把手後，透過其中一份借來修改台詞，兩邊之後都會讀到新台詞。節點只有一份。

---

## 先走深，或一層一層走

[LeetCode 104 · Maximum Depth of Binary Tree](https://leetcode.com/problems/maximum-depth-of-binary-tree/) 問從根到最遠一站會經過幾個節點。根算一站，空樹是 0。用第 28 課的遞迴，先算完左支再算右支，取較深的那支加 1。這種先沿一支往深處探索的走法叫**深度優先搜尋（DFS）**。

| 回傳順序 | 左深度 | 右深度 | 本站深度 |
| --- | --- | --- | --- |
| 頂橘 | 0 | 0 | 1 |
| 泡湯 | 0 | 1 | 2 |
| 吃草 | 0 | 0 | 1 |
| 門口 | 2 | 1 | 3 |

[LeetCode 102 · Binary Tree Level Order Traversal](https://leetcode.com/problems/binary-tree-level-order-traversal/) 要交回每層從左到右的值。先讀完近的一層，再讀遠的一層，叫**廣度優先搜尋（BFS）**。等待處理的節點進**佇列**，先進的先出。Rust 的 `VecDeque` 叫雙端佇列，兩端都能放入或取出。這裡只用 `push_back` 從尾端放，`pop_front` 從前端取。開始一層時先記下 `len()`，這次只取這麼多個。

| 本次取出 | 佇列前 → 後 | 這層何時結束 |
| --- | --- | --- |
| 門口 | 泡湯、吃草 | 已取完 1 個 |
| 泡湯 | 吃草、頂橘 | 還要取吃草 |
| 吃草 | 頂橘 | 已取完 2 個 |
| 頂橘 | 空 | 已取完 1 個 |

> ⚠️ 直覺陷阱
>
> 處理「泡湯」時會把「頂橘」放進佇列，但得先讀完同層的「吃草」。若用一直變動的佇列長度當作這一層的筆數，會把不同層混在一起。

---

## 讓程式讀出深度和每層台詞

`let Some(handle) = root else { return 0; };` 取出 `Some` 裡的把手。遇到 `None` 就走 `else`，直接結束這次函式。借到的節點可用點號讀欄位。BFS 在已確認佇列有整層的筆數時，用 `unwrap()` 從 `pop_front()` 的 `Some` 取出把手。

`&'static str` 在這裡用來保存寫在程式裡的台詞，文字可從程式開始用到結束。

```rust
use std::cell::RefCell;
use std::collections::VecDeque;
use std::rc::Rc;

type Link = Option<Rc<RefCell<TreeNode>>>;

struct TreeNode {
    line: &'static str,
    left: Link,
    right: Link,
}

fn scene(line: &'static str, left: Link, right: Link) -> Link {
    Some(Rc::new(RefCell::new(TreeNode { line, left, right })))
}

fn depth(root: Link) -> usize {
    let Some(handle) = root else { return 0; };
    let node = handle.borrow();
    1 + depth(node.left.clone()).max(depth(node.right.clone()))
}

fn levels(root: Link) -> Vec<Vec<&'static str>> {
    let mut result = Vec::new();
    let mut waiting = VecDeque::new();
    if let Some(root) = root {
        waiting.push_back(root);
    }
    while !waiting.is_empty() {
        let count = waiting.len();
        let mut row = Vec::new();
        for _ in 0..count {
            let handle = waiting.pop_front().unwrap();
            let node = handle.borrow();
            row.push(node.line);
            if let Some(left) = node.left.clone() {
                waiting.push_back(left);
            }
            if let Some(right) = node.right.clone() {
                waiting.push_back(right);
            }
        }
        result.push(row);
    }
    result
}

fn main() {
    let orange = scene("頂橘", None, None);
    let bath = scene("泡湯", None, orange);
    let grass = scene("吃草", None, None);
    let door = scene("門口", bath, grass);
    assert_eq!(depth(door.clone()), 3);
    assert_eq!(levels(door), vec![vec!["門口"], vec!["泡湯", "吃草"], vec!["頂橘"]]);
    println!("對話核對通過");
}
```

兩種走法都讀 `n` 個節點各一次，時間 `O(n)`。結果另計。DFS 同時保留的呼叫最多跟樹高 `h` 一樣多，額外空間 `O(h)`。BFS 佇列最多混有相鄰兩層的節點，若最寬一層是 `w` 個，額外空間是 `O(w)`。

---

## 自己試試

完成 `depth` 和 `levels`。樹的表示和上頁一樣，練習用數字當台詞編號。空樹的深度是 0，逐層結果應是空清單。每層先放左邊再放右邊。按 **Ctrl+R** 核對空樹、單節、只有右支和左右深度不同的樹。

```exercise
use std::cell::RefCell;
use std::collections::VecDeque;
use std::rc::Rc;

type Link = Option<Rc<RefCell<TreeNode>>>;

struct TreeNode {
    line: i32,
    left: Link,
    right: Link,
}

fn depth(root: Link) -> usize {
    todo!()
}

fn levels(root: Link) -> Vec<Vec<i32>> {
    todo!()
}
```

```check
fn scene(line: i32, left: Link, right: Link) -> Link {
    Some(Rc::new(RefCell::new(TreeNode { line, left, right })))
}

fn main() {
    assert_eq!(depth(None), 0);
    assert_eq!(levels(None), Vec::<Vec<i32>>::new());
    let leaf = scene(9, None, None);
    assert_eq!(depth(leaf.clone()), 1);
    assert_eq!(levels(leaf), vec![vec![9]]);
    let right_only = scene(8, None, scene(9, None, None));
    assert_eq!(depth(right_only.clone()), 2);
    assert_eq!(levels(right_only), vec![vec![8], vec![9]]);
    let left = scene(2, None, scene(4, None, None));
    let root = scene(1, left, scene(3, None, None));
    assert_eq!(depth(root.clone()), 3);
    assert_eq!(levels(root), vec![vec![1], vec![2, 3], vec![4]]);
}
```

```solution
use std::cell::RefCell;
use std::collections::VecDeque;
use std::rc::Rc;

type Link = Option<Rc<RefCell<TreeNode>>>;

struct TreeNode {
    line: i32,
    left: Link,
    right: Link,
}

fn depth(root: Link) -> usize {
    let Some(handle) = root else { return 0; };
    let node = handle.borrow();
    1 + depth(node.left.clone()).max(depth(node.right.clone()))
}

fn levels(root: Link) -> Vec<Vec<i32>> {
    let mut result = Vec::new();
    let mut waiting = VecDeque::new();
    if let Some(root) = root {
        waiting.push_back(root);
    }
    while !waiting.is_empty() {
        let count = waiting.len();
        let mut row = Vec::new();
        for _ in 0..count {
            let handle = waiting.pop_front().unwrap();
            let node = handle.borrow();
            row.push(node.line);
            if let Some(left) = node.left.clone() {
                waiting.push_back(left);
            }
            if let Some(right) = node.right.clone() {
                waiting.push_back(right);
            }
        }
        result.push(row);
    }
    result
}
```

左邊所有值較小、右邊所有值較大，且每個節點都遵守這個規則的二元樹，叫**二元搜尋樹**。[LeetCode 98 · Validate Binary Search Tree](https://leetcode.com/problems/validate-binary-search-tree/) 問樹裡每個節點的值是否都守住來自上層的大小界線。[LeetCode 226 · Invert Binary Tree](https://leetcode.com/problems/invert-binary-tree/) 要交換每一站的左右分支。也可回到第 24 課的 239，想想怎麼從佇列前端移掉過期索引，從後端移掉被新值比下去的索引。
