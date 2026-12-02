## The ground can loop back around

Capybara's hot-spring map has grass, planks, and stone walls. When you click a patch of grass in the map editor, it should mark all the connected grass too. In the game, a patrolling Grass Imp has to go around the stone walls and reach the player in as few steps as possible. Both jobs treat the map as a **graph**.

A graph is made of **nodes** and the **edges** that connect them. On a grid map, one coordinate `(row, col)` is one node. When you can walk from one tile to another, there is an edge between them, and the two are **neighbors**. Here each tile has at most four neighbors: up, down, left, and right. You can't cut across a diagonal. A general graph can also be stored as a list, for example `vec![vec![1, 2], vec![0], vec![0]]` means node 0 can reach 1 and 2, and nodes 1 and 2 can both walk back to 0. That form is called an **adjacency list**. On a grid map, you can work out the neighbors on the spot from the coordinates.

Compared with the tree in lesson 30, a graph can reach the same node by more than one route. Walking along edges and ending up back where you started is called a **cycle**. A group of tiles that can all reach one another through some edges is a **connected region**. Keep a visit record of the same size as the map, noting which tiles you've already discovered, so you can walk a whole region and stop.

> ⚠️ Intuition trap
>
> Take four tiles in a square. Walk from top-left to top-right, bottom-right, and bottom-left, and the next step leads back to top-left. Remembering only the previous tile can't stop this loop. Mark each tile the first time you discover it, and when another path reaches the same tile you can skip it.

---

## Mark matching ground with depth-first search

[LeetCode 733 · Flood Fill](https://leetcode.com/problems/flood-fill/) starts from a given cell and recolors everything you can reach through same-colored neighbors. In the game, that's like marking all ground of the same kind connected to the start. Use 1 for grass and 0 for other ground. Starting from the top-left corner, the grass in the bottom-right corner only touches this region diagonally, so it doesn't get marked.

| Row | Three tiles | Marked |
| --- | --- | --- |
| 0 | 1, 1, 0 | yes, yes, no |
| 1 | 1, 0, 0 | yes, no, no |
| 2 | 0, 0, 1 | no, no, no |

Lesson 30's DFS went deep using the call stack. Here we use lesson 25's `Vec` as a stack instead: push each matching neighbor you discover, then pop the most recent one and keep exploring from there. The marks themselves are the visit record, and this example returns a table of marks. If the top-left tile pushes the one below it first and then the one to its right, the three tiles come out in this order.

| Popped | Newly marked | Stack, bottom → top |
| --- | --- | --- |
| (0, 0) | (1, 0), (0, 1) | (1, 0), (0, 1) |
| (0, 1) | none | (1, 0) |
| (1, 0) | none | empty |

[LeetCode 200 · Number of Islands](https://leetcode.com/problems/number-of-islands/) treats matching tiles as land and asks how many separate pieces of land there are. Scan the whole map. Each time you meet unmarked land, count one more island, then use DFS to mark that whole region, so later tiles from the same island get skipped.

---

## Walk a whole region with a stack

First build a table that's all `false`. If the start is inside the map, read its ground value, mark it, and push it on the stack. Each time you find a new tile with the same value, mark it first and then push it, so no tile is visited twice. The shared `neighbors` function checks the borders before adding or subtracting indexes. Every row of the map has the same width.

```rust
fn neighbors(cell: (usize, usize), rows: usize, cols: usize) -> Vec<(usize, usize)> {
    let (row, col) = cell;
    let mut next = Vec::new();
    if row > 0 {
        next.push((row - 1, col));
    }
    if row + 1 < rows {
        next.push((row + 1, col));
    }
    if col > 0 {
        next.push((row, col - 1));
    }
    if col + 1 < cols {
        next.push((row, col + 1));
    }
    next
}

fn mark_region(map: &[Vec<u8>], start: (usize, usize)) -> Vec<Vec<bool>> {
    let mut marked: Vec<_> = map.iter().map(|row| vec![false; row.len()]).collect();
    let (row, col) = start;
    if row >= map.len() || col >= map[row].len() {
        return marked;
    }

    let tile = map[row][col];
    let mut pending = vec![start];
    marked[row][col] = true;
    while let Some(cell) = pending.pop() {
        for (r, c) in neighbors(cell, map.len(), map[0].len()) {
            if !marked[r][c] && map[r][c] == tile {
                marked[r][c] = true;
                pending.push((r, c));
            }
        }
    }
    marked
}

fn main() {
    let tiles = vec![vec![1, 1, 0], vec![1, 0, 0], vec![0, 0, 1]];
    assert_eq!(mark_region(&tiles, (0, 0)),
               vec![vec![true, true, false], vec![true, false, false],
                    vec![false, false, false]]);
    println!("Grass marking check passed");
}
```

---

## Every step costs the same for the Grass Imp

The Grass Imp is at `(0, 0)` and Capybara is at `(0, 2)`. A stone wall sits between them, but there's a way around below. Each number is the fewest steps the Grass Imp needs to reach that tile. In lesson 30, BFS read the dialogue one level at a time. Here each level is exactly one more step.

| Row | Col 0 | Col 1 | Col 2 |
| --- | --- | --- | --- |
| 0 | 0 (Grass Imp) | stone wall | 4 (player) |
| 1 | 1 | 2 | 3 |
| 2 | 2 | 3 | 4 |

Give the start a distance of 0 and put it in the queue. Each time, take a tile from the front, give every valid neighbor that hasn't been discovered yet a distance of "this tile's distance plus 1", and add it to the back. The table below adds new neighbors in the order down first, then right.

| Step | Tiles taken out | Newly queued |
| --- | --- | --- |
| 0 | (0, 0) | (1, 0) |
| 1 | (1, 0) | (2, 0), (1, 1) |
| 2 | (2, 0), (1, 1) | (2, 1), (1, 2) |
| 3 | (2, 1), (1, 2) | (2, 2), (0, 2) |
| 4 | (2, 2), (0, 2) | none |

> ⚠️ Intuition trap
>
> DFS might go down and around first and take 6 steps before it finds the player. When every step costs the same, BFS handles tiles from nearest to farthest, so the first time it finds the player, you know the shortest path is 4 steps.

---

## Let the queue remember the shortest distance

[LeetCode 994 · Rotting Oranges](https://leetcode.com/problems/rotting-oranges/) asks how long it takes for rot to spread to every fresh orange in a crate, if it spreads to neighboring spots every minute. The Grass Imp has a single starting point. For the oranges problem, you can put every already-rotten spot into the queue with distance 0, then spread outward level by level in the same way. The answer is the time the last orange is affected. If some fresh orange can never be reached, report that it can't be done.

The program below uses `Option<usize>` to record distance, where `None` means not yet discovered. The visit record is also the table of shortest steps. It reuses the `neighbors` function from the previous program to find adjacent tiles.

```rust
use std::collections::VecDeque;

fn neighbors(cell: (usize, usize), rows: usize, cols: usize) -> Vec<(usize, usize)> {
    let (row, col) = cell;
    let mut next = Vec::new();
    if row > 0 {
        next.push((row - 1, col));
    }
    if row + 1 < rows {
        next.push((row + 1, col));
    }
    if col > 0 {
        next.push((row, col - 1));
    }
    if col + 1 < cols {
        next.push((row, col + 1));
    }
    next
}

fn shortest_steps(map: &[Vec<bool>], start: (usize, usize),
                  goal: (usize, usize)) -> Option<usize> {
    for (row, col) in [start, goal] {
        if row >= map.len() || col >= map[row].len() || !map[row][col] {
            return None;
        }
    }

    let mut distance = vec![vec![None; map[0].len()]; map.len()];
    let mut waiting = VecDeque::new();
    distance[start.0][start.1] = Some(0);
    waiting.push_back(start);

    while let Some(cell) = waiting.pop_front() {
        let steps = distance[cell.0][cell.1].unwrap();
        if cell == goal {
            return Some(steps);
        }
        for (r, c) in neighbors(cell, map.len(), map[0].len()) {
            if map[r][c] && distance[r][c].is_none() {
                distance[r][c] = Some(steps + 1);
                waiting.push_back((r, c));
            }
        }
    }
    None
}

fn main() {
    let map = vec![vec![true, false, true],
                   vec![true, true, true],
                   vec![true, true, true]];
    assert_eq!(shortest_steps(&map, (0, 0), (0, 2)), Some(4));
    assert_eq!(shortest_steps(&map, (0, 0), (0, 1)), None);
    println!("The Grass Imp needs 4 steps to reach you");
}
```

With `r` rows and `c` columns, the tables for DFS and BFS have at most `r × c` cells. Each cell enters and leaves the waiting list at most once, and each visit looks at four directions at most. Add the time to set up the table, and when the map has tiles the total is `O(r × c)`. If there are rows but every row is empty, the marking program only has to create empty lists row by row. The marked or distance table takes `O(r × c)` space, and the DFS stack or BFS queue holds at most that many tiles. With an adjacency list, walking a whole graph with `V` nodes and `E` edges from the start takes `O(V + E)` time, because each node is handled once and you also look through the edges listed for each node.

---

## Try it yourself

Finish `mark_region` and `shortest_steps`. The map might be empty, but all rows have the same width. `mark_region` spreads from the start across ground with the same value and returns marks of the same size. If the start is outside the map, return a table of all `false`. In `shortest_steps`, `true` means walkable and `false` means a wall. Return `None` if the start or goal is out of bounds, is on a wall, or can't be reached from the other. Press **Ctrl+R** to check going around a loop of tiles, diagonal separation, a detour, an unreachable goal, and arriving without moving.

```exercise
use std::collections::VecDeque;

fn neighbors(cell: (usize, usize), rows: usize, cols: usize) -> Vec<(usize, usize)> {
    let (row, col) = cell;
    let mut next = Vec::new();
    if row > 0 {
        next.push((row - 1, col));
    }
    if row + 1 < rows {
        next.push((row + 1, col));
    }
    if col > 0 {
        next.push((row, col - 1));
    }
    if col + 1 < cols {
        next.push((row, col + 1));
    }
    next
}

fn mark_region(map: &[Vec<u8>], start: (usize, usize)) -> Vec<Vec<bool>> {
    todo!()
}

fn shortest_steps(map: &[Vec<bool>], start: (usize, usize),
                  goal: (usize, usize)) -> Option<usize> {
    todo!()
}
```

```check
fn main() {
    let tiles = vec![vec![1, 1, 0], vec![1, 1, 0], vec![0, 0, 1]];
    assert_eq!(mark_region(&tiles, (0, 0)),
               vec![vec![true, true, false], vec![true, true, false],
                    vec![false, false, false]]);
    assert_eq!(mark_region(&[vec![0, 0, 1]], (0, 1)), vec![vec![true, true, false]]);
    assert_eq!(mark_region(&[vec![1]], (5, 0)), vec![vec![false]]);
    assert_eq!(mark_region(&[], (0, 0)), Vec::<Vec<bool>>::new());
    assert_eq!(mark_region(&[vec![]], (0, 0)), vec![Vec::<bool>::new()]);

    let path = vec![vec![true, false, true], vec![true, true, true],
                    vec![true, true, true]];
    assert_eq!(shortest_steps(&path, (0, 0), (0, 2)), Some(4));
    assert_eq!(shortest_steps(&path, (0, 0), (2, 1)), Some(3));
    assert_eq!(shortest_steps(&path, (1, 1), (1, 1)), Some(0));
    assert_eq!(shortest_steps(&path, (0, 1), (0, 1)), None);
    assert_eq!(shortest_steps(&path, (0, 0), (5, 1)), None);
    assert_eq!(shortest_steps(&path, (5, 1), (0, 0)), None);
    assert_eq!(shortest_steps(&[vec![true, false, true]], (0, 0), (0, 2)), None);
    assert_eq!(shortest_steps(&[], (0, 0), (0, 0)), None);
}
```

```solution
use std::collections::VecDeque;

fn neighbors(cell: (usize, usize), rows: usize, cols: usize) -> Vec<(usize, usize)> {
    let (row, col) = cell;
    let mut next = Vec::new();
    if row > 0 {
        next.push((row - 1, col));
    }
    if row + 1 < rows {
        next.push((row + 1, col));
    }
    if col > 0 {
        next.push((row, col - 1));
    }
    if col + 1 < cols {
        next.push((row, col + 1));
    }
    next
}

fn mark_region(map: &[Vec<u8>], start: (usize, usize)) -> Vec<Vec<bool>> {
    let mut marked: Vec<_> = map.iter().map(|row| vec![false; row.len()]).collect();
    let (row, col) = start;
    if row >= map.len() || col >= map[row].len() {
        return marked;
    }

    let tile = map[row][col];
    let mut pending = vec![start];
    marked[row][col] = true;
    while let Some(cell) = pending.pop() {
        for (r, c) in neighbors(cell, map.len(), map[0].len()) {
            if !marked[r][c] && map[r][c] == tile {
                marked[r][c] = true;
                pending.push((r, c));
            }
        }
    }
    marked
}

fn shortest_steps(map: &[Vec<bool>], start: (usize, usize),
                  goal: (usize, usize)) -> Option<usize> {
    for (row, col) in [start, goal] {
        if row >= map.len() || col >= map[row].len() || !map[row][col] {
            return None;
        }
    }

    let mut distance = vec![vec![None; map[0].len()]; map.len()];
    let mut waiting = VecDeque::new();
    distance[start.0][start.1] = Some(0);
    waiting.push_back(start);

    while let Some(cell) = waiting.pop_front() {
        let steps = distance[cell.0][cell.1].unwrap();
        if cell == goal {
            return Some(steps);
        }
        for (r, c) in neighbors(cell, map.len(), map[0].len()) {
            if map[r][c] && distance[r][c].is_none() {
                distance[r][c] = Some(steps + 1);
                waiting.push_back((r, c));
            }
        }
    }
    None
}
```

[LeetCode 127 · Word Ladder](https://leetcode.com/problems/word-ladder/) treats each word as a node and connects words that differ by one letter, then uses BFS to find the shortest chain of changes. When some edges cost more than others to walk, you can practice finding the cheapest total in lesson 37 with [LeetCode 743 · Network Delay Time](https://leetcode.com/problems/network-delay-time/).
