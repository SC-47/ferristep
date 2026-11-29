## 查到第一個達標的經驗門檻

卡比巴拉想查升級板上第一個至少需要 6 點的門檻。經驗表是 `[2, 4, 6, 6, 9]`。門檻已從小排到大，中間的 6 合格，但前面可能也有 6。若中間是 4，就知道它和更左邊的都太低。每次拿中間一格來判斷，讓待查範圍大致砍半，這叫**二分搜尋**。

沿用第 12 課的半開範圍 `left..right`，包含左端，到了右端就停。左端之前已確定不合格，右端起若還有資料，都已確定合格。每次看 `mid = left + (right - left) / 2`。

- 中間值低於目標，排除中間和左邊，令 `left = mid + 1`。
- 中間值達標，中間或更左都可能是第一筆。令 `right = mid`，把中間留作已知合格的邊界。
- 當 `left == right`，這一格就是兩側的分界。若分界正好等於清單長度，表示全都沒達標。

| 待查 | mid | 讀到 | 新範圍 |
| --- | --- | --- | --- |
| `0..5` | 2 | 6 | `0..2` |
| `0..2` | 1 | 4 | `2..2` |

```rust
fn first_at_least(xp: &[i32], target: i32) -> Option<usize> {
    let mut left = 0;
    let mut right = xp.len();
    while left < right {
        let mid = left + (right - left) / 2;
        if xp[mid] < target {
            left = mid + 1;
        } else {
            right = mid;
        }
    }
    if left < xp.len() {
        Some(left)
    } else {
        None
    }
}

fn main() {
    assert_eq!(first_at_least(&[2, 4, 6, 6, 9], 6), Some(2));
    println!("{:?}", first_at_least(&[2, 4, 5, 6, 6], 6));
}
```

從 16 格出發，待查筆數最多依序剩 8、4、2、1、0。輸入加倍只多約一次比較，記作 `O(log n)` 時間，也就是看最多能對半幾次。額外只存端點和中點，是 `O(1)` 空間。

> ⚠️ 直覺陷阱
>
> `[2, 4, 6, 6, 6, 9]` 的第一個中間點是索引 3，值是 6，但第一個合格的是索引 2。要一路縮到範圍空掉。若原表亂排，例如 `[2, 9, 4, 6]`，見到中間的 4 就排除左側會錯過 9。

---

## 找到剛好能過關的最低速度

橫向捲軸有幾段分開計時的溫泉木道。卡比巴拉每回合只跑其中一段，這一段到終點後，即使還有餘力也要等下一回合才跑下一段。路長都是正整數。要在限定回合內全跑完，最慢可以選哪個整數速度？速度越快，所需回合只會變少或持平。因此速度排成一排，會先是超時的，再來全是可行的。即使沒有事先列出速度表，也能二分找第一個可行速度。

[LeetCode 875 · Koko Eating Bananas](https://leetcode.com/problems/koko-eating-bananas/) 把路段換成一堆堆香蕉，速度換成每小時能吃幾根，每小時至多處理一堆。速度至少是 1。因為題目給的時數至少跟堆數一樣多，速度等於最大堆時一定可行。拿最大堆當右端，它一開始就是合格邊界。整數除法會捨掉餘數，因此一堆若有剩，要再加一小時。下面用第 04 課的 `%` 檢查餘數。

以堆數量 `[4, 8, 9]` 和 5 小時為例。先從最小候選速度 1 開始，已知合格端是 9。

| 待查速度 | 試算速度 | 需時 | 新範圍 |
| --- | --- | --- | --- |
| `1..9` | 5 | 1 + 2 + 2 = 5 | `1..5` |
| `1..5` | 3 | 2 + 3 + 3 = 8 | `4..5` |
| `4..5` | 4 | 1 + 2 + 3 = 6 | `5..5` |

```rust
struct Solution;

fn fits(piles: &[i32], speed: i32, hours: i32) -> bool {
    let mut remaining = hours;
    for pile in piles {
        let mut cost = *pile / speed;
        if *pile % speed != 0 {
            cost += 1;
        }
        if cost > remaining {
            return false;
        }
        remaining -= cost;
    }
    true
}

impl Solution {
    pub fn min_eating_speed(piles: Vec<i32>, h: i32) -> i32 {
        let mut left = 1;
        let mut right = 1;
        for pile in &piles {
            if *pile > right {
                right = *pile;
            }
        }
        while left < right {
            let mid = left + (right - left) / 2;
            if fits(&piles, mid, h) {
                right = mid;
            } else {
                left = mid + 1;
            }
        }
        left
    }
}

fn main() {
    assert_eq!(Solution::min_eating_speed(vec![4, 8, 9], 5), 5);
    assert_eq!(Solution::min_eating_speed(vec![4, 8, 9], 3), 9);
    assert_eq!(Solution::min_eating_speed(vec![1], 1), 1);
    println!("速度核對通過");
}
```

有 `n` 堆、最大堆 `m` 根時，先走一遍找最大堆。測一次速度最多走遍 `n` 堆，最多測約 `log m` 次，因此總時間是 `O(n × (1 + log m))`。其中的 1 算進找最大堆那一趟，即使最大堆只有 1 根也要掃。除輸入外只存幾個數字，額外空間 `O(1)`。

---

## 自己試試

完成升級板的 `first_at_least`。表已排好，回傳第一個達標的索引或 `None`。用一段會越來越短的半開範圍處理。按 **Ctrl+R** 核對空表、全合格、全不合格、剛好最後一格達標和重複門檻。

```exercise
fn first_at_least(xp: &[i32], target: i32) -> Option<usize> {
    todo!()
}
```

```check
fn main() {
    assert_eq!(first_at_least(&[], 6), None);
    assert_eq!(first_at_least(&[3], 3), Some(0));
    assert_eq!(first_at_least(&[3], 4), None);
    assert_eq!(first_at_least(&[2, 4, 6, 6, 6, 9], 6), Some(2));
    assert_eq!(first_at_least(&[2, 4, 6, 6, 9], 5), Some(2));
    assert_eq!(first_at_least(&[2, 4, 6], 1), Some(0));
    assert_eq!(first_at_least(&[2, 4, 6], 7), None);
    assert_eq!(first_at_least(&[2, 4, 6], 6), Some(2));
}
```

```solution
fn first_at_least(xp: &[i32], target: i32) -> Option<usize> {
    let mut left = 0;
    let mut right = xp.len();
    while left < right {
        let mid = left + (right - left) / 2;
        if xp[mid] < target {
            left = mid + 1;
        } else {
            right = mid;
        }
    }
    if left < xp.len() {
        Some(left)
    } else {
        None
    }
}
```

把排序表的尾段搬到最前面，例如 `[1, 2, 4, 5, 8]` 變成 `[5, 8, 1, 2, 4]`，這叫**旋轉**。[LeetCode 33 · Search in Rotated Sorted Array](https://leetcode.com/problems/search-in-rotated-sorted-array/) 要找指定值，[LeetCode 153 · Find Minimum in Rotated Sorted Array](https://leetcode.com/problems/find-minimum-in-rotated-sorted-array/) 要找最小值。兩題都用互不相同的數字。先畫出中點，看看哪一側仍是排好的，或比較中點與最右邊來猜最小值在哪側。
