## 試完一種裝備搭配就收回來

卡比巴拉有主手和副手兩個欄位。背包裡有橘之鏢、泡湯盾和草草扇，各一件。同一件裝備只能占一欄，主副手對調也算另一種搭配。用第 28 課的遞迴一次挑一欄，先試一種選擇，等後續搭配都試過，再把選擇撤回，這個做法叫**回溯**。

用 `path` 記下這一次選了哪些裝備，用 `used` 以索引記下哪些裝備已在欄位裡。下面用編號 2、5、3 代替裝備名稱。從橘之鏢 2 開始，看副手如何換下一件。

| 動作 | path | 已占用的編號 |
| --- | --- | --- |
| 放 2 到主手 | `[2]` | 2 |
| 放 5 到副手，記下結果 | `[2, 5]` | 2、5 |
| 撤回 5 | `[2]` | 2 |
| 放 3 到副手，記下結果 | `[2, 3]` | 2、3 |
| 撤回 3，主手 2 的分支已試完 | `[2]` | 2 |
| 撤回 2，準備換主手 | `[]` | 無 |

> ⚠️ 直覺陷阱
>
> 從遞迴回來時，這次借來的 `&mut` 會交回，但改過的清單依然保有改動。只做 `path.pop()` 也不夠，還要把那件的 `used[index]` 設回 `false`，才輪得到下一條路使用它。

---

## 選擇、探索、撤回

[LeetCode 46 · Permutations](https://leetcode.com/problems/permutations/) 給你一組互異的數字，要列出把它們全用上時的各種擺法。原本兩欄的遊戲只填兩次。要改成題目的全排列，就把欄數設成數字的個數。當 `path.len() == slots`，這條路已填滿，用 `clone()` 保留一份結果，再回到上一欄繼續試。

```rust
fn explore(items: &[i32], slots: usize, path: &mut Vec<i32>,
           used: &mut [bool], result: &mut Vec<Vec<i32>>) {
    if path.len() == slots {
        result.push(path.clone());
        return;
    }

    for index in 0..items.len() {
        if used[index] {
            continue;
        }
        used[index] = true;
        path.push(items[index]);

        explore(items, slots, path, used, result);

        path.pop();
        used[index] = false;
    }
}

fn arrangements(items: &[i32], slots: usize) -> Vec<Vec<i32>> {
    let mut result = Vec::new();
    let mut path = Vec::new();
    let mut used = vec![false; items.len()];
    explore(items, slots, &mut path, &mut used, &mut result);
    result
}

fn main() {
    assert_eq!(arrangements(&[2, 5, 3], 2),
               vec![vec![2, 5], vec![2, 3], vec![5, 2],
                    vec![5, 3], vec![3, 2], vec![3, 5]]);
    assert_eq!(arrangements(&[2, 5, 3], 3).len(), 6);
    println!("換裝順序核對通過");
}
```

有 `n` 件裝備時，兩欄各有 `n`、`n - 1` 個可選。第一層有 `n` 條路，每條還要掃 `n` 個索引，存一組兩欄結果只複製兩件，所以時間 `O(n²)`。填滿 `n` 欄時，可選數依次是 `n`、`n - 1`，一直到 1，相乘寫成 `n!`，叫階乘。每組要複製 `n` 筆。倒數一欄有 `n!` 次呼叫，再往前一欄少一半。越靠近開頭，呼叫數又至少少一半，所以所有未填滿的呼叫加起來少於 `2 × n!` 次，每次最多掃 `n` 個索引，總時間 `O(n × n!)`。不計結果，兩種情況的 `used`、目前路徑和等待回傳的呼叫合計占 `O(n)` 空間。

---

## 自己試試

完成 `qualifying_pairs`。背包是一排強度，兩個欄位要放不同索引的裝備。用回溯填主手和副手，兩欄強度合計至少 `target` 才記錄結果。回傳每組的索引，按輸入索引由小到大試每一欄。就算兩件同強度，仍是不同裝備。先把兩個 `i32` 轉成第 03 課的 `i64` 再相加，避免總強度超出 `i32`。按 **Ctrl+R** 核對無解、不同候選順序、相同強度，以及後面的分支也能用回先前的裝備。

```exercise
fn qualifying_pairs(power: &[i32], target: i64) -> Vec<Vec<usize>> {
    todo!()
}
```

```check
fn main() {
    assert_eq!(qualifying_pairs(&[], 0), Vec::<Vec<usize>>::new());
    assert_eq!(qualifying_pairs(&[9], 9), Vec::<Vec<usize>>::new());
    assert_eq!(qualifying_pairs(&[2, 5, 3], 10), Vec::<Vec<usize>>::new());
    assert_eq!(qualifying_pairs(&[2, 5, 3], 7),
               vec![vec![0, 1], vec![1, 0], vec![1, 2], vec![2, 1]]);
    assert_eq!(qualifying_pairs(&[5, 3, 2], 7),
               vec![vec![0, 1], vec![0, 2], vec![1, 0], vec![2, 0]]);
    assert_eq!(qualifying_pairs(&[4, 4], 8), vec![vec![0, 1], vec![1, 0]]);
    assert_eq!(qualifying_pairs(&[i32::MAX, i32::MAX], 4_294_967_294),
               vec![vec![0, 1], vec![1, 0]]);
}
```

```solution
fn explore(power: &[i32], target: i64, path: &mut Vec<usize>,
           used: &mut [bool], result: &mut Vec<Vec<usize>>) {
    if path.len() == 2 {
        let total = i64::from(power[path[0]]) + i64::from(power[path[1]]);
        if total >= target {
            result.push(path.clone());
        }
        return;
    }

    for index in 0..power.len() {
        if used[index] {
            continue;
        }
        used[index] = true;
        path.push(index);

        explore(power, target, path, used, result);

        path.pop();
        used[index] = false;
    }
}

fn qualifying_pairs(power: &[i32], target: i64) -> Vec<Vec<usize>> {
    let mut result = Vec::new();
    let mut path = Vec::new();
    let mut used = vec![false; power.len()];
    explore(power, target, &mut path, &mut used, &mut result);
    result
}
```

[LeetCode 39 · Combination Sum](https://leetcode.com/problems/combination-sum/) 可重複選一個數字，找出總和剛好的組合。[LeetCode 78 · Subsets](https://leetcode.com/problems/subsets/) 對每件物品試選或不選，列出各種選取結果。[LeetCode 79 · Word Search](https://leetcode.com/problems/word-search/) 則試著沿相鄰格子拼出一個字，每條路上同一格只能用一次。
