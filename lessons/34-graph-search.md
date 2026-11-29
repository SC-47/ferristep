## 地面可以繞一圈接回來

卡比巴拉的溫泉地圖有草地、木板和石牆。地圖編輯器點一塊草地，要把相連的草地一起標記。遊戲裡巡邏草怪則要繞過石牆，用最少步走到玩家身邊。兩件事都可以把地圖看成一張**圖**。

圖由**節點**和連接節點的**邊**組成。在格子地圖，一個座標 `(列, 欄)` 是一個節點。可從一格走到另一格時，兩點之間有邊，互稱**相鄰點**。這裡每一格最多只有上、下、左、右四個相鄰點，斜角跨不過去。一般的圖也能存成清單，例如 `vec![vec![1, 2], vec![0], vec![0]]` 表示節點 0 可到 1、2，節點 1 和 2 都可走回 0。這種表示叫**相鄰清單**。格子地圖可用座標當場算鄰居。

與第 30 課的樹相比，圖裡同一點可能有多條路能到。沿邊走一圈回到原點叫**循環**。能透過某些邊彼此到達的一群格子叫**連通區**。準備一張同尺寸的走訪紀錄，記下哪些格已發現，才能走完連通區並停下。

> ⚠️ 直覺陷阱
>
> 四塊格子排成正方形，從左上走到右上、右下、左下，下一步仍會回左上。只記上一格擋不住這個循環。把格子第一次發現時就標記，從別條路遇到同一格便能跳過。

---

## 用深度優先標記同類地面

[LeetCode 733 · Flood Fill](https://leetcode.com/problems/flood-fill/) 從指定的小格出發，把能沿同色相鄰格走到的地方換色。在遊戲裡，這相當於標記和起點相連的同類地面。以 1 表示草、0 表示其他地面。從左上角出發時，右下角那塊草只與這一區斜角接近，所以不會標到。

| 列 | 地面三格 | 標記結果 |
| --- | --- | --- |
| 0 | 1、1、0 | 是、是、否 |
| 1 | 1、0、0 | 是、否、否 |
| 2 | 0、0、1 | 否、否、否 |

第 30 課的 DFS 用呼叫堆疊走深。這裡改用第 25 課的 `Vec` 當堆疊，放入發現的同類鄰居，再取出最後放的那一格接著探索。標記本身就是走訪紀錄。本例回傳一張標記表。若左上那格先把下方再把右方入堆疊，三格的取出順序如下。

| 取出 | 新標記 | 堆疊底 → 頂 |
| --- | --- | --- |
| (0, 0) | (1, 0)、(0, 1) | (1, 0)、(0, 1) |
| (0, 1) | 無 | (1, 0) |
| (1, 0) | 無 | 空 |

[LeetCode 200 · Number of Islands](https://leetcode.com/problems/number-of-islands/) 把同類格換成陸地，問有幾片分開的陸地。掃過整張圖，每遇到沒標記的陸地就加一座島，再沿 DFS 把那一整區標起來，後面掃到同一島的格子就跳過。

---

## 用堆疊走完一整區

先建立全為 `false` 的表。起點在地圖內時，讀出起點的地面值，標記它並放進堆疊。每次找到同值的新格就先標記再放入，避免重複走訪。共用的 `neighbors` 先檢查邊界才做索引加減。地圖各列同寬。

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
    println!("草地標記核對通過");
}
```

---

## 草怪每一步都算一樣遠

草怪在 `(0, 0)`，卡比巴拉在 `(0, 2)`。中間有一塊石牆，下方可繞行。數字表示草怪抵達該格最少要走幾步。第 30 課用 BFS 按層讀對話，這裡的每一層剛好就是多走一步。

| 列 | 欄 0 | 欄 1 | 欄 2 |
| --- | --- | --- | --- |
| 0 | 0（草怪） | 石牆 | 4（玩家） |
| 1 | 1 | 2 | 3 |
| 2 | 2 | 3 | 4 |

先給起點距離 0，放進佇列。每次從前端取出一格，把尚未發現的合法鄰居記為「這一格的距離加 1」，再排到尾端。下表以先下、再右的順序擺放新鄰居。

| 步數 | 取出的格子 | 新排入的格子 |
| --- | --- | --- |
| 0 | (0, 0) | (1, 0) |
| 1 | (1, 0) | (2, 0)、(1, 1) |
| 2 | (2, 0)、(1, 1) | (2, 1)、(1, 2) |
| 3 | (2, 1)、(1, 2) | (2, 2)、(0, 2) |
| 4 | (2, 2)、(0, 2) | 無 |

> ⚠️ 直覺陷阱
>
> DFS 先往下繞可能走 6 步才找到玩家。每步成本相同時，BFS 由近到遠處理，第一次發現玩家就知道最短是 4 步。

---

## 讓佇列記住最短距離

[LeetCode 994 · Rotting Oranges](https://leetcode.com/problems/rotting-oranges/) 問一箱橘子每分鐘往相鄰位置擴散後，要等多久才會影響所有新鮮橘子。草怪是單一起點。橘子題可把所有一開始已腐壞的位置都以距離 0 放入佇列，再做同樣的逐層擴散。答案取最後受影響的時間。若仍有碰不到的新鮮橘子，就回報無法完成。

以下程式用 `Option<usize>` 記距離，`None` 表示尚未發現。走訪紀錄同時是最短步數表。沿用上一個程式的 `neighbors` 找相鄰格。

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
    println!("草怪抵達需走 4 步");
}
```

有 `r` 列、`c` 欄時，DFS 與 BFS 的表格最多有 `r × c` 格。每格最多進入、離開待處理清單一次，每次最多看四個方向，加上初始化表格的時間，有地圖格子時共 `O(r × c)`。若有列但每列是空的，標記程式只需逐列建立空清單。標記表或距離表占 `O(r × c)` 空間，DFS 堆疊與 BFS 佇列也最多各存這麼多格。若改用相鄰清單，從起點走完整張有 `V` 點、`E` 邊的圖，時間是 `O(V + E)`，因為每點處理一次，還要看完各點列出的邊。

---

## 自己試試

完成 `mark_region` 與 `shortest_steps`。地圖可能是空的，但各列同寬。`mark_region` 從起點沿同值地面擴散，回傳同尺寸的標記。起點超出地圖就回傳全為 `false` 的表。`shortest_steps` 的 `true` 表示可走，`false` 表示牆。起點或終點越界、在牆上，或彼此走不到時回傳 `None`。按 **Ctrl+R** 核對格子繞圈、斜角隔開、繞路、無法抵達和原地抵達。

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

[LeetCode 127 · Word Ladder](https://leetcode.com/problems/word-ladder/) 把每個詞當節點，相差一個字母的詞可以連邊，用 BFS 找最短的換詞路。若有的邊走一次花的成本不同，可以在第 37 課用 [LeetCode 743 · Network Delay Time](https://leetcode.com/problems/network-delay-time/) 練習找總時間最短的做法。
