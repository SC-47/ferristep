## A search box follows the shared beginning

Capybara types "Ice" into the gear chest and wants to know whether any gear starts with "Ice," such as the Ice Cape and the Ice Rod. When a full name is typed in, the chest also has to be able to tell whether that piece of gear really exists.

Split each name into lesson 11's `char` values, start from the root as in lesson 30's tree, and follow one branch per character. A tree that shares beginnings by character like this is a **trie (prefix tree)**. A prefix is a piece taken from the start of a string. Each node uses lesson 18's `HashMap<char, usize>` to record "next character → child node index," and all the nodes go into the same `Vec`, with index 0 as the root. Even if the list gets moved to a new place in memory, the indexes are still valid.

Add a `terminal` boolean to mark a full name. Start by adding "Ice Cape," then try a few inserts and lookups.

| Action | Characters walked from the root | State of the last stop |
| --- | --- | --- |
| Add Ice Cape | I → c → e → space → C → a → p → e | The last e is a full name |
| Look up Ice | I → c → e | The path exists, but e isn't marked yet |
| Add Ice Cap | I → c → e → space → C → a → p | Reuse the old path, and mark p as a full name |
| Look up Ice Cap | I → c → e → space → C → a → p | A full name, and you can still walk on to the e |

> ⚠️ Intuition trap
>
> Being able to follow "Ice" to a node only tells you that some name starts with "Ice." A node can be the last stop of a full name and also have a branch leading to longer names.

---

## Insert, look up a full name, look up a prefix

[LeetCode 208 · Implement Trie (Prefix Tree)](https://leetcode.com/problems/implement-trie-prefix-tree/) asks you to build an object that can store words, look up a whole word, and look up a beginning. The problem uses English letters, and this lesson demonstrates with gear names, whose capitals and spaces work just as well, since a `char` can be any of them. When inserting, if a branch is missing, create a new stop, and tick the box only after the whole word is walked. When looking up, if a branch is missing, hand back `None`. If the path finishes, hand back the index. `if let Some(&next)` takes out the index from the lookup, and `&next` makes `next` hold a number you can use directly.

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
    gear.insert("Ice Cape");
    gear.insert("Ice Rod");
    assert_eq!(gear.starts_with("Ice"), true);
    assert_eq!(gear.search("Ice"), false);
    gear.insert("Ice Cap");
    assert_eq!(gear.search("Ice Cap"), true);
    assert_eq!(gear.search("Ice Cape"), true);
    println!("Gear search checks passed");
}
```

If the input has `m` characters, each character does a fixed number of lookups, index reads, or additions, so the average time is `O(m)`. For inserts, this estimate spreads the occasional time spent growing the `Vec` across the individual operations. An insert adds at most `m` stops. A lookup only holds the current index and where it's reading, so its extra space is `O(1)`. If the whole tree stores `p` different non-empty prefixes, it has `p + 1` nodes and `p` branches, so the storage space is `O(p + 1)`.

---

## Try it yourself

Finish the `Trie`'s insert and its two kinds of lookup. Node 0 is the root. Press **Ctrl+R** to check shared beginnings, a prefix only, a shorter full name, repeated inserts, and a path that doesn't exist. Gear names use non-empty strings. When you look up a beginning with an empty string, you walk zero steps and land on the root, so it returns `true`. Looking up an empty full name returns `false`.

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
    assert_eq!(gear.starts_with("Ice"), false);
    gear.insert("Ice Cape");
    gear.insert("Ice Rod");
    assert_eq!(gear.starts_with("Ice"), true);
    assert_eq!(gear.search("Ice"), false);
    assert_eq!(gear.search("Ice Rod"), true);
    assert_eq!(gear.search("Ice Cap"), false);
    gear.insert("Ice Cap");
    gear.insert("Ice Cap");
    assert_eq!(gear.search("Ice Cap"), true);
    assert_eq!(gear.search("Ice Cape"), true);
    assert_eq!(gear.starts_with("Ice Ring"), false);
    assert_eq!(gear.nodes.len(), 12);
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

[LeetCode 211 · Design Add and Search Words Data Structure](https://leetcode.com/problems/design-add-and-search-words-data-structure/) adds one more kind of lookup. When you see a `.`, you can step along any letter. Think about how lesson 28's recursion could try out the rest of the characters down every branch.
