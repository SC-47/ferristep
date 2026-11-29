## 把待播提示串起來

卡比巴拉進溫泉時，遊戲依序顯示「摘橘子」、「掛毛巾」、「入湯」。回顧畫面想從最近一則開始播。先看提示在程式裡怎麼接起來。

每一站稱為一個**節點**，存這一站的值和下一站。一整串叫**鏈結串列**，只要有第一站，就能沿著 `next` 找下去。用第 16 課的 `Option` 表示可能有下一站，`None` 表示走到底了。第一站也用同樣的型別，所以整串可以是空的。

`Box::new(value)` 把值放到第 08 課認識的記憶體堆積，交回一個擁有它的把手。把手本身大小固定，交接把手也會交接裡面的值。`ListNode` 直接包含另一個 `ListNode` 時，Rust 無法算出一個節點要留多大的空間。用 `next: Option<Box<ListNode>>`，每站只須留下一站的把手或空值的位置。

最動到所有權的一步是 `node.next.take()`。它交出欄位的舊值，這一格同時變成 `None`。原先接在 `node` 後面的整串，現在由接住回傳值的變數持有。

> ⚠️ 直覺陷阱
>
> 呼叫 `take()` 後，從 `node.next` 已走不到原來的下一站。若要保住後段，先用變數接起來。只把尾節設成新的第一站也接不回其他節點，必須逐一重接每個 `next`。

---

## 一次反接一站

[LeetCode 206 · Reverse Linked List](https://leetcode.com/problems/reverse-linked-list/) 給你一串單向相接的節點，交回反接完成後的第一站。把提示暫用編號 1、2、3 表示。手上分成 `remaining`（未處理）和 `reversed`（已反接）兩串，每輪拆下未處理的第一站，再接到已反接的一串前面。

| 拆下 | 取出的後段 | 接好後的 reversed |
| --- | --- | --- |
| 1 | 2 → 3 | 1 |
| 2 | 3 | 2 → 1 |
| 3 | 空 | 3 → 2 → 1 |

`while let Some(mut node) = remaining` 在還有第一站時接手它，迴圈內再讓 `remaining` 接手後段。每輪最後，`reversed` 擁有剛接好的第一站。

```rust
struct ListNode {
    value: i32,
    next: Option<Box<ListNode>>,
}

fn reverse_list(mut remaining: Option<Box<ListNode>>) -> Option<Box<ListNode>> {
    let mut reversed = None;
    while let Some(mut node) = remaining {
        remaining = node.next.take();
        node.next = reversed;
        reversed = Some(node);
    }
    reversed
}

fn main() {
    let last = Box::new(ListNode { value: 3, next: None });
    let middle = Box::new(ListNode { value: 2, next: Some(last) });
    let first = Box::new(ListNode { value: 1, next: Some(middle) });
    let mut reversed = reverse_list(Some(first));
    let mut playback = Vec::new();
    while let Some(node) = reversed {
        playback.push(node.value);
        reversed = node.next;
    }
    assert_eq!(playback, vec![3, 2, 1]);
    println!("{playback:?}");
}
```

有 `n` 站，就拆接 `n` 次，時間是 `O(n)`。原節點都保留下來，只暫存固定數量的把手，額外空間是 `O(1)`。

---

## 自己試試

完成 `reverse_list`，把原節點逐一接到反轉後的串列。先用 `take()` 留住還沒處理的後段，再改接 `next`。按 **Ctrl+R** 核對空串、單節、多節的順序及長度。相同編號的提示也要全部保留。

```exercise
struct ListNode {
    value: i32,
    next: Option<Box<ListNode>>,
}

fn reverse_list(mut remaining: Option<Box<ListNode>>) -> Option<Box<ListNode>> {
    todo!()
}
```

```check
fn verify(values: &[i32], expected: &[i32]) {
    let mut head = None;
    let mut addresses = Vec::new();
    for &value in values.iter().rev() {
        let node = Box::new(ListNode { value, next: head });
        addresses.push(&*node as *const ListNode);
        head = Some(node);
    }
    let mut actual = reverse_list(head);
    for (&value, &address) in expected.iter().zip(&addresses) {
        let node = actual.expect("少了一個節點");
        assert_eq!(node.value, value);
        assert_eq!(&*node as *const ListNode, address);
        actual = node.next;
    }
    assert_eq!(actual.is_none(), true);
}

fn main() {
    verify(&[], &[]);
    verify(&[9], &[9]);
    verify(&[2, 5, 2, 3], &[3, 2, 5, 2]);
}
```

```solution
struct ListNode {
    value: i32,
    next: Option<Box<ListNode>>,
}

fn reverse_list(mut remaining: Option<Box<ListNode>>) -> Option<Box<ListNode>> {
    let mut reversed = None;
    while let Some(mut node) = remaining {
        remaining = node.next.take();
        node.next = reversed;
        reversed = Some(node);
    }
    reversed
}
```

[LeetCode 21 · Merge Two Sorted Lists](https://leetcode.com/problems/merge-two-sorted-lists/) 要把兩串已排好的節點接成一串。先比較兩串的第一站。[LeetCode 23 · Merge k Sorted Lists](https://leetcode.com/problems/merge-k-sorted-lists/) 把同一件事擴到多串。等第 32 課學會優先取出最小值，再想怎麼少做幾次比較。
