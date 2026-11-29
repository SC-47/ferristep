## 搜尋框沿著共同的開頭走

卡比巴拉在裝備箱輸入「冰」，要知道有沒有以「冰」開頭的裝備，例如冰湯帽和冰草杖。輸入完整名稱時，還要能查到這件裝備是否真的存在。

把名字拆成第 11 課的 `char`，從第 30 課的樹根出發，一個字走一條分支。這種按字元共用開頭的樹叫 **Trie（前綴樹）**。前綴就是字串從開頭取出的一段。每個節點用第 18 課的 `HashMap<char, usize>` 記下「下一個字 → 子節點索引」，所有節點放進同一個 `Vec`，索引 0 是根。清單就算搬到新的記憶體位置，索引也仍然有效。

另加一個 `terminal` 布林值標記完整名稱。先加入「冰湯帽」，再試幾次插入與查詢。

| 動作 | 從根走過的字 | 最後一站的狀態 |
| --- | --- | --- |
| 加入冰湯帽 | 冰 → 湯 → 帽 | 帽是完整名稱 |
| 查詢冰 | 冰 | 已有路，冰還未標記 |
| 加入冰湯 | 冰 → 湯 | 沿用舊路，把湯標成完整 |
| 查詢冰湯 | 冰 → 湯 | 完整名稱，仍可走到帽 |

> ⚠️ 直覺陷阱
>
> 能沿著「冰」走到一個節點，只能說有名稱以「冰」開頭。節點可以同時是完整名稱的最後一站，又有通往更長名稱的分支。

---

## 插入、查完整名稱、查前綴

[LeetCode 208 · Implement Trie (Prefix Tree)](https://leetcode.com/problems/implement-trie-prefix-tree/) 要你做一個能存詞、查整個詞、查開頭的物件。題目用英文字母，這裡以裝備的中文字示範。插入時遇到缺的分支就新建一站，整個詞走完才打勾。查詢時遇到缺的分支就交回 `None`。路走完則交回索引。用 `if let Some(&next)` 取出查表得到的索引，`&next` 讓 `next` 保存一份可直接使用的數字。

```rust
use std::collections::HashMap;

struct Node {
    children: HashMap<char, usize>,
    terminal: bool,
}

impl Node {
    fn new() -> Self {
        Self { children: HashMap::new(), terminal: false }
    }
}

struct Trie {
    nodes: Vec<Node>,
}

impl Trie {
    fn new() -> Self {
        Self { nodes: vec![Node::new()] }
    }

    fn insert(&mut self, name: &str) {
        let mut current = 0;
        for ch in name.chars() {
            if let Some(&next) = self.nodes[current].children.get(&ch) {
                current = next;
            } else {
                let next = self.nodes.len();
                self.nodes.push(Node::new());
                self.nodes[current].children.insert(ch, next);
                current = next;
            }
        }
        self.nodes[current].terminal = true;
    }

    fn follow(&self, text: &str) -> Option<usize> {
        let mut current = 0;
        for ch in text.chars() {
            if let Some(&next) = self.nodes[current].children.get(&ch) {
                current = next;
            } else {
                return None;
            }
        }
        Some(current)
    }

    fn search(&self, name: &str) -> bool {
        match self.follow(name) {
            Some(index) => self.nodes[index].terminal,
            None => false,
        }
    }

    fn starts_with(&self, prefix: &str) -> bool {
        self.follow(prefix).is_some()
    }
}

fn main() {
    let mut gear = Trie::new();
    gear.insert("冰湯帽");
    gear.insert("冰草杖");
    assert_eq!(gear.starts_with("冰"), true);
    assert_eq!(gear.search("冰"), false);
    gear.insert("冰湯");
    assert_eq!(gear.search("冰湯"), true);
    assert_eq!(gear.search("冰湯帽"), true);
    println!("裝備搜尋核對通過");
}
```

輸入有 `m` 個字，每字做固定次數的查表、讀索引或新增，平均時間 `O(m)`。插入的估算把 `Vec` 偶爾擴大所花的時間分攤到各次操作。插入最多新增 `m` 站，查詢只暫存目前的索引和逐字讀取的位置，額外空間是 `O(1)`。整棵樹若存了 `p` 個不同的非空前綴，就有 `p + 1` 個節點和 `p` 條分支，保存空間是 `O(p + 1)`。

---

## 自己試試

完成 `Trie` 的插入和兩種查詢。節點 0 是根。按 **Ctrl+R** 核對共同開頭、只有前綴、較短的完整名稱、重複插入和查不到的路。裝備名稱使用非空字串。用空字串查開頭時，只要走零步就到根，所以回傳 `true`。查完整空名稱則回傳 `false`。

```exercise
use std::collections::HashMap;

struct Node {
    children: HashMap<char, usize>,
    terminal: bool,
}

impl Node {
    fn new() -> Self {
        Self { children: HashMap::new(), terminal: false }
    }
}

struct Trie {
    nodes: Vec<Node>,
}

impl Trie {
    fn new() -> Self {
        Self { nodes: vec![Node::new()] }
    }

    fn insert(&mut self, name: &str) {
        todo!()
    }

    fn search(&self, name: &str) -> bool {
        todo!()
    }

    fn starts_with(&self, prefix: &str) -> bool {
        todo!()
    }
}
```

```check
fn main() {
    let mut gear = Trie::new();
    assert_eq!(gear.starts_with(""), true);
    assert_eq!(gear.search(""), false);
    assert_eq!(gear.starts_with("冰"), false);
    gear.insert("冰湯帽");
    gear.insert("冰草杖");
    assert_eq!(gear.starts_with("冰"), true);
    assert_eq!(gear.search("冰"), false);
    assert_eq!(gear.search("冰草杖"), true);
    assert_eq!(gear.search("冰湯"), false);
    gear.insert("冰湯");
    gear.insert("冰湯");
    assert_eq!(gear.search("冰湯"), true);
    assert_eq!(gear.search("冰湯帽"), true);
    assert_eq!(gear.starts_with("冰湯環"), false);
    assert_eq!(gear.nodes.len(), 6);
}
```

```solution
use std::collections::HashMap;

struct Node {
    children: HashMap<char, usize>,
    terminal: bool,
}

impl Node {
    fn new() -> Self {
        Self { children: HashMap::new(), terminal: false }
    }
}

struct Trie {
    nodes: Vec<Node>,
}

impl Trie {
    fn new() -> Self {
        Self { nodes: vec![Node::new()] }
    }

    fn insert(&mut self, name: &str) {
        let mut current = 0;
        for ch in name.chars() {
            if let Some(&next) = self.nodes[current].children.get(&ch) {
                current = next;
            } else {
                let next = self.nodes.len();
                self.nodes.push(Node::new());
                self.nodes[current].children.insert(ch, next);
                current = next;
            }
        }
        self.nodes[current].terminal = true;
    }

    fn follow(&self, text: &str) -> Option<usize> {
        let mut current = 0;
        for ch in text.chars() {
            if let Some(&next) = self.nodes[current].children.get(&ch) {
                current = next;
            } else {
                return None;
            }
        }
        Some(current)
    }

    fn search(&self, name: &str) -> bool {
        match self.follow(name) {
            Some(index) => self.nodes[index].terminal,
            None => false,
        }
    }

    fn starts_with(&self, prefix: &str) -> bool {
        self.follow(prefix).is_some()
    }
}
```

[LeetCode 211 · Design Add and Search Words Data Structure](https://leetcode.com/problems/design-add-and-search-words-data-structure/) 多了一種查法。看到 `.` 時，可以用任何一個字母走一步。想想第 28 課的遞迴如何替每條分支試完剩下的字。
