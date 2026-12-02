## Open one door and two groups of respawn points connect

Capybara keeps unlocking two-way doors inside the hot spring. Every time a door opens, the game has to be able to answer whether two respawn points are connected. The graph search from lesson 34 could walk the map from scratch each time, but here doors only get added. We can keep the groups we worked out last time.

Every position has one slot in the `parent` list, holding the next index to move to when you climb upward. At the start every position points to itself, so each one is its own group. Follow the indexes upward and stop when you reach a position that points to itself. That position is the group's **representative**, which is the root of the tree. If two points find the same representative, they are in the same group.

This technique is called **union-find**. A query finds the representative, and a merge points one group's representative at the other group's representative. Attaching the smaller group's root under the larger group's root makes long chains less likely. When the two are the same size, let the first endpoint's root be the representative. You only need to keep the sizes at the root positions.

One problem gives you an undirected graph with one more edge than a tree. Add the edges in input order and find the one whose two ends were already connected when you added it. The problem numbers nodes from 1, but below we use the game's numbering from 0. [LeetCode 684 · Redundant Connection](https://leetcode.com/problems/redundant-connection/)

If you only want to count how many groups are left, start from the number of positions and subtract 1 each time a merge succeeds. Another problem gives direct links between cities and asks how many groups there are in total. [LeetCode 547 · Number of Provinces](https://leetcode.com/problems/number-of-provinces/)

---

## Find the representative and shorten the path on the way

Let 0 to 4 stand for five respawn points. Find the representative first, then walk the same path again and link every stop on it directly to the representative. This is called **path compression**, and it saves a few steps next time. Here is `parent` after each step.

| Operation | Representatives found | parent (positions 0 to 4) |
| --- | --- | --- |
| Start | each is its own representative | 0, 1, 2, 3, 4 |
| Open 0 ↔ 1 | 0, 1 | 0, 0, 2, 3, 4 |
| Open 2 ↔ 3 | 2, 3 | 0, 0, 2, 2, 4 |
| Open 0 ↔ 2 | 0, 2 | 0, 0, 0, 2, 4 |
| Query 3 and 0 | both 0 | 0, 0, 0, 0, 4 |
| Open 1 ↔ 3 again | both 0, a door that wasn't needed | 0, 0, 0, 0, 4 |
| Query 3 and 4 | 0, 4 | 0, 0, 0, 0, 4 |

> ⚠️ Intuition trap
>
> After opening 0 ↔ 2, position 3 still points to 2, but following 2 still gets you to 0. The whole group has merged, and 2, which used to be the representative, now has a new representative. The program only remembers groups. If you also want to know which doors the game actually has to walk through, you have to keep the original graph.

---

## Two lists for links and sizes

A query shortens links, so `find` needs `&mut self`. Before shortening on the way back, save the original next stop so you can keep following the old path upward. `(0..count).collect()` gathers the valid indexes into a list in order.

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
    println!("Door connection check passed");
}
```

With `n` positions, setup walks `n` slots. If a position ends up one level deeper because of a merge, its original group must have at least doubled, because only the smaller group gets attached to the other. So one query or merge takes at most a logarithmic number of steps, which is `O(log n)` for `n ≥ 2`. Path compression makes the average number of steps even smaller over many operations in a row. The two lists have `n` slots each, so the extra space is `O(n)`.

---

## Try it yourself

Finish `door_report`. Process the two-way doors `(a, b)` in the order given. For each door, report one boolean: `true` if the two were already connected before the door opened, and `false` if this door merged them into a new group. Every endpoint is a valid index smaller than `count`. Press **Ctrl+R** to check connecting by a detour, opening a door twice, and positions that started out separate.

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
