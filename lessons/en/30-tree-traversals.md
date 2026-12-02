## A conversation can branch two ways

At the hot-spring gate, Capybara picks "Soak" or "Graze." After walking to "Soak," there's one more choice, "Orange Balance." Treat each line of dialogue as lesson 29's node. A node can lead to several next stops, and a branching structure like this is called a **tree**. The first stop is the **root**. Starting from the root, every later node has exactly one path that reaches it. Below, each stop has at most a left and a right **child**, so it's called a **binary tree**.

| Level | Line | Next stop |
| --- | --- | --- |
| 1 | Gate | Left "Soak," right "Graze" |
| 2 | Soak | Right "Orange Balance" |
| 2 | Graze | None |
| 3 | Orange Balance | None |

This time, both the dialogue screen and the program need to hold on to the same line through handles. `Rc::new(value)` creates the first handle with shared ownership, and `Rc::clone(&handle)` hands out another handle that points at the same data. The data is only reclaimed when the last owner's handle is gone. `Rc` keeps count of how many owners there are. If the shared data also needs to be changed, wrap it in `RefCell::new(value)`. Use `borrow()` to borrow it to read, and `borrow_mut()` to borrow it to change. `RefCell` checks lesson 10's borrowing rules while the program runs. As long as a read borrow is still active, you can't borrow it to change at the same time, and if you force it, the program stops with an error. Let the read borrow end at the closing brace first, then make the change.

`type Link = Option<Rc<RefCell<TreeNode>>>;` uses `type` to give a long type a reusable name. Each branch can be `None`, or a shared handle to another node. The `left.clone()` below copies the has-it-or-not state. If there's a node, you get one more `Rc` handle.

> ⚠️ Intuition trap
>
> Once you give the dialogue screen an `Rc` handle, if you borrow one of them to change a line, both sides will read the new line afterward. There's only one node.

---

## Go deep first, or go one level at a time

[LeetCode 104 · Maximum Depth of Binary Tree](https://leetcode.com/problems/maximum-depth-of-binary-tree/) asks how many nodes you pass through from the root to the farthest stop. The root counts as one stop, and an empty tree is 0. Using lesson 28's recursion, finish working out the left branch, then the right, and take the deeper one plus 1. This way of exploring, going deep along one branch first, is called **depth-first search (DFS)**.

| Return order | Left depth | Right depth | This stop's depth |
| --- | --- | --- | --- |
| Orange Balance | 0 | 0 | 1 |
| Soak | 0 | 1 | 2 |
| Graze | 0 | 0 | 1 |
| Gate | 2 | 1 | 3 |

[LeetCode 102 · Binary Tree Level Order Traversal](https://leetcode.com/problems/binary-tree-level-order-traversal/) wants the values of each level, from left to right. Reading the whole near level first and then the farther level is called **breadth-first search (BFS)**. The nodes waiting to be handled go into a **queue**, first in, first out. Rust's `VecDeque` is a double-ended queue, where both ends can add or remove. Here you only use `push_back` to add at the back and `pop_front` to take from the front. At the start of a level, note down `len()`, and take only that many this time.

| Taken out this time | Queue, front → back | When this level ends |
| --- | --- | --- |
| Gate | Soak, Graze | 1 taken, all done |
| Soak | Graze, Orange Balance | Still need to take Graze |
| Graze | Orange Balance | 2 taken, all done |
| Orange Balance | Empty | 1 taken, all done |

> ⚠️ Intuition trap
>
> When you handle "Soak," you put "Orange Balance" into the queue, but you have to finish reading "Graze" on the same level first. If you use the queue's constantly changing length as the count for this level, you'll mix different levels together.

---

## Have the program read the depth and each level's lines

`let Some(handle) = root else { return 0; };` takes the handle out of the `Some`. On `None`, it goes to the `else` branch and ends the function right there. A borrowed node lets you read its fields with a dot. In BFS, once you've confirmed the queue holds a whole level's worth of entries, use `unwrap()` to take the handle out of the `Some` from `pop_front()`.

`&'static str` is used here to keep the dialogue written in the program, since that text can be used from the program's start to its end.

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
    let orange = scene("Orange Balance", None, None);
    let bath = scene("Soak", None, orange);
    let grass = scene("Graze", None, None);
    let door = scene("Gate", bath, grass);
    assert_eq!(depth(door.clone()), 3);
    assert_eq!(levels(door), vec![vec!["Gate"], vec!["Soak", "Graze"], vec!["Orange Balance"]]);
    println!("Dialogue checks passed");
}
```

Both ways of walking read each of the `n` nodes once, so the time is `O(n)`. The result is counted separately. DFS holds at most as many calls at once as the tree's height `h`, so the extra space is `O(h)`. The BFS queue holds at most nodes from two adjacent levels at once, and if the widest level has `w` nodes, the extra space is `O(w)`.

---

## Try it yourself

Finish `depth` and `levels`. The tree is represented the same way as on the last page, and the exercise uses numbers as line IDs. An empty tree has depth 0, and its level-by-level result should be an empty list. On each level, put the left side first and then the right. Press **Ctrl+R** to check an empty tree, a single node, a tree with only a right branch, and a tree where the left and right depths differ.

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

A binary tree where everything on the left is smaller, everything on the right is larger, and every node follows that rule, is called a **binary search tree**. [LeetCode 98 · Validate Binary Search Tree](https://leetcode.com/problems/validate-binary-search-tree/) asks whether every node's value in the tree stays within the size limits handed down from above. [LeetCode 226 · Invert Binary Tree](https://leetcode.com/problems/invert-binary-tree/) wants you to swap the left and right branches of every stop. You can also go back to problem 239 from lesson 24, and think about how to remove expired indexes from the front of a queue, and indexes that a new value has beaten from the back.
