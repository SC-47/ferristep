## 開一扇門，兩群復活點就相通

卡比巴拉陸續解鎖溫泉裡的雙向門。遊戲每開一扇門，就要能回答兩處復活點是否相通。第 34 課的圖搜尋可以從頭走一次，但這裡門只會增加。我們可以保留上次分好的群組。

每個位置在 `parent` 清單裡有一格，存往上找時要去的下一個索引。一開始每個位置指向自己，獨自成群。沿索引一路找，遇到指向自己的位置時就停。它是這群的**代表點**，也就是這棵樹的根。兩點找到同一個代表，就在同一群。

這個做法叫**並查集**。查詢是找代表，合併是把其中一群的代表指向另一群的代表。把較小群的根接到較大群的根，可以減少連結變長的機會。同樣大時，讓第一個端點的根當代表。大小只需要在根的位置維護。

有一題給的雙向圖比一棵樹多一條邊。按輸入順序加邊，找出加入時兩端已經相通的那一條。題目從 1 編號，以下用遊戲從 0 開始的編號。[LeetCode 684 · Redundant Connection](https://leetcode.com/problems/redundant-connection/)

若只想數剩幾群，可以從位置數開始，每次成功合併就減 1。另一題給的是城市之間的直接連線，要回傳總共有幾群。[LeetCode 547 · Number of Provinces](https://leetcode.com/problems/number-of-provinces/)

---

## 找到代表，順便把路縮短

用 0 到 4 代表五處復活點。先找到代表，再沿剛才的路走一次，把路上每一站直接接到代表。這叫**路徑壓縮**，下次就能少走幾站。以下是每一步後的 `parent`。

| 操作 | 找到的代表 | parent（位置 0 到 4） |
| --- | --- | --- |
| 起始 | 各自代表自己 | 0、1、2、3、4 |
| 開 0 ↔ 1 | 0、1 | 0、0、2、3、4 |
| 開 2 ↔ 3 | 2、3 | 0、0、2、2、4 |
| 開 0 ↔ 2 | 0、2 | 0、0、0、2、4 |
| 查 3 和 0 | 都是 0 | 0、0、0、0、4 |
| 再開 1 ↔ 3 | 都是 0，門多開了 | 0、0、0、0、4 |
| 查 3 和 4 | 0、4 | 0、0、0、0、4 |

> ⚠️ 直覺陷阱
>
> 開 0 ↔ 2 後，3 雖然還指向 2，沿 2 仍能走到 0。整群已合在一起，原本當代表的 2 也換了代表。程式只記群組，若還想知道遊戲中實際要穿過哪些門，得保留原圖。

---

## 用兩張清單記連結和人數

查詢會改短連結，所以 `find` 需要 `&mut self`。回頭縮短前，先把原本的下一站存起來，才能繼續沿舊路往上走。`(0..count).collect()` 把有效索引依序收進清單。

```rust
struct Groups {
    parent: Vec<usize>,
    size: Vec<usize>,
}

impl Groups {
    fn new(count: usize) -> Self {
        Self {
            parent: (0..count).collect(),
            size: vec![1; count],
        }
    }

    fn find(&mut self, mut point: usize) -> usize {
        let mut root = point;
        while self.parent[root] != root {
            root = self.parent[root];
        }

        while point != root {
            let next = self.parent[point];
            self.parent[point] = root;
            point = next;
        }
        root
    }

    fn open(&mut self, a: usize, b: usize) -> bool {
        let a_root = self.find(a);
        let b_root = self.find(b);
        if a_root == b_root {
            return true;
        }

        let (large, small) = if self.size[a_root] >= self.size[b_root] {
            (a_root, b_root)
        } else {
            (b_root, a_root)
        };
        self.parent[small] = large;
        self.size[large] += self.size[small];
        false
    }
}

fn door_report(count: usize, doors: &[(usize, usize)]) -> Vec<bool> {
    let mut groups = Groups::new(count);
    let mut report = Vec::new();
    for &(a, b) in doors {
        report.push(groups.open(a, b));
    }
    report
}

fn main() {
    let mut groups = Groups::new(5);
    assert!(!groups.open(0, 1));
    assert!(!groups.open(2, 3));
    assert!(!groups.open(0, 2));
    assert_eq!(groups.parent, vec![0, 0, 0, 2, 4]);
    assert_eq!(groups.find(3), 0);
    assert_eq!(groups.parent, vec![0, 0, 0, 0, 4]);
    assert!(groups.open(1, 3));
    assert_eq!(groups.find(4), 4);
    assert_eq!(door_report(3, &[(0, 1), (1, 2), (0, 2)]), vec![false, false, true]);
    println!("門的連通紀錄核對通過");
}
```

有 `n` 個位置時，初始化要走 `n` 格。某個位置因合併多走一層時，它原本的群一定至少加倍，因為較小群才會被接到另一群。因此單次查詢或合併最多走對數量級的步數，對 `n ≥ 2` 是 `O(log n)`。路徑壓縮讓連續多次操作時的平均步數更少。兩張清單各有 `n` 格，額外空間是 `O(n)`。

---

## 自己試試

完成 `door_report`。依序處理傳入的雙向門 `(a, b)`。每扇門回報一個布林值，若開門前已相通就回報 `true`，若這次合成新的一群就回報 `false`。所有端點都是小於 `count` 的有效索引。按 **Ctrl+R** 核對繞路相通、重複開門和原本獨立的位置。

```exercise
fn door_report(count: usize, doors: &[(usize, usize)]) -> Vec<bool> {
    todo!()
}
```

```check
fn main() {
    assert_eq!(door_report(0, &[]), vec![]);
    assert_eq!(door_report(1, &[(0, 0)]), vec![true]);
    assert_eq!(door_report(5, &[(0, 1), (2, 3), (0, 2), (1, 3), (3, 4), (4, 0)]),
               vec![false, false, false, true, false, true]);
    assert_eq!(door_report(4, &[(0, 1), (1, 0), (0, 1), (3, 1)]),
               vec![false, true, true, false]);
}
```

```solution
struct Groups {
    parent: Vec<usize>,
    size: Vec<usize>,
}

impl Groups {
    fn new(count: usize) -> Self {
        Self {
            parent: (0..count).collect(),
            size: vec![1; count],
        }
    }

    fn find(&mut self, mut point: usize) -> usize {
        let mut root = point;
        while self.parent[root] != root {
            root = self.parent[root];
        }

        while point != root {
            let next = self.parent[point];
            self.parent[point] = root;
            point = next;
        }
        root
    }

    fn open(&mut self, a: usize, b: usize) -> bool {
        let a_root = self.find(a);
        let b_root = self.find(b);
        if a_root == b_root {
            return true;
        }

        let (large, small) = if self.size[a_root] >= self.size[b_root] {
            (a_root, b_root)
        } else {
            (b_root, a_root)
        };
        self.parent[small] = large;
        self.size[large] += self.size[small];
        false
    }
}

fn door_report(count: usize, doors: &[(usize, usize)]) -> Vec<bool> {
    let mut groups = Groups::new(count);
    let mut report = Vec::new();
    for &(a, b) in doors {
        report.push(groups.open(a, b));
    }
    report
}
```
