## 用欄位記住一位角色

上一課，卡比巴拉花金幣買了橘之鏢，也試穿了溫泉毛巾披風。現在要在你的橫向捲軸遊戲裡同時記住角色的名字、血量和經驗。**結構**是把幾個相關的值合在一起的型別。用 `struct` 定義結構，每個有名字的部分叫**欄位**，各自有型別。

用 `Player { ... }` 建立一份角色資料。把欄位的名字寫在冒號左邊，這次要存的值寫在右邊。之後可用點號取欄位，例如 `hero.hp`。

```rust
struct Player {
    name: String,
    hp: i32,
    xp: i32,
}

fn main() {
    let mut hero = Player {
        name: String::from("卡比巴拉"), hp: 6, xp: 2,
    };
    let friend = Player {
        name: String::from("小水豚"), hp: 8, xp: 0,
    };
    hero.hp = 7;
    println!("{}：血量 {}，經驗 {}", hero.name, hero.hp, hero.xp);
    println!("{}：血量 {}，經驗 {}", friend.name, friend.hp, friend.xp);
}
```

> ⚠️ 直覺陷阱
>
> 兩位角色的名字欄都叫 `name`，但兩次 `Player { ... }` 各自建立了一份資料。試把 `hero.hp = 7` 換成 `hero.name = String::from("泡湯隊長")`。猜猜哪一行的名字會變，再按 **Ctrl+R** 核對。

---

## 用方法查看或修改裝備

**方法**是跟一種型別放在一起、可以用點號對某個值呼叫的函式。用 `impl Gear` 把這些函式寫在 `Gear` 的定義旁。呼叫 `dart.show()` 時，`self` 指這次點號左邊的裝備。回想第 06 課的參數和第 10 課的借用，第一個參數 `&self` 表示借來讀，`&mut self` 表示借來改。點號呼叫會替你借用左邊的值，借來改的原值要用 `let mut` 宣告。

```rust
struct Gear {
    name: String,
    price: i32,
    durability: i32,
}

impl Gear {
    fn show(&self) {
        println!("{}：{} 枚金幣，耐久 {}", self.name, self.price, self.durability);
    }

    fn repair(&mut self, points: i32) {
        self.durability = self.durability + points;
    }
}

fn main() {
    let mut dart = Gear {
        name: String::from("橘之鏢"), price: 6, durability: 3,
    };
    dart.show();
    dart.repair(2);
    dart.show();
}
```

`dart.repair(2)` 裡的 2 交給 `points`。猜猜最後一次查看的耐久，再執行。這次仍由 `dart` 保管整份裝備資料。

---

## 看懂解題用的 impl Solution

解題網站常先放好 `impl Solution`，請你在裡面補函式。下方的 `struct Solution;` 只宣告一個沒有欄位的型別，好讓這段獨立範例也能跑。`pub` 表示這個函式可以給其他部分的程式呼叫。

`heal_amount` 沒有 `self` 參數，呼叫前不用建立角色。這種寫在 `impl` 裡、跟型別放在一起的函式，寫成 `型別::函式(參數)` 呼叫。第 08 課用過的 `String::from` 也用同樣的寫法。

```rust
struct Solution;

impl Solution {
    pub fn heal_amount(hp: i32, limit: i32) -> i32 {
        limit - hp
    }
}

fn main() {
    println!("離滿血還差 {} 點", Solution::heal_amount(6, 10));
}
```

解題時，網站會用它指定的名字和參數呼叫你寫好的函式。

---

## 自己試試

卡比巴拉走到溫泉休息。完成 `heal`，用借來的修改權把血量加上 `points`。這次回復量介於 0 到 10 點，血量上限是各角色自己的 `max_hp`。先算新血量，再用第 04 課的 `if` 決定寫回原計算結果或上限。按 **Ctrl+R**，核對一般回復、滿血上限和另一位角色的血量。

```exercise
struct Player {
    hp: i32,
    max_hp: i32,
}

impl Player {
    fn heal(&mut self, points: i32) {
        todo!()
    }
}
```

```check
fn main() {
    let mut hero = Player { hp: 4, max_hp: 10 };
    let mut friend = Player { hp: 6, max_hp: 8 };
    hero.heal(2);
    assert_eq!(hero.hp, 6);
    hero.heal(9);
    assert_eq!(hero.hp, 10);
    assert_eq!(friend.hp, 6);
    friend.heal(3);
    assert_eq!(friend.hp, 8);
    assert_eq!(hero.hp, 10);
}
```

```solution
struct Player {
    hp: i32,
    max_hp: i32,
}

impl Player {
    fn heal(&mut self, points: i32) {
        let healed = self.hp + points;
        if healed > self.max_hp {
            self.hp = self.max_hp;
        } else {
            self.hp = healed;
        }
    }
}
```
