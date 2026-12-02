## 候選、已穿戴、角色狀態

在你的橫向捲軸遊戲裡，卡比巴拉可以手持橘之鏢、穿溫泉毛巾披風，也可以只選其中一件。**配置**就是這次選好的裝備和技能。上一課的挑選清單可以決定選單上顯示哪些名字。玩家選好之後，由角色資料記住真正穿在身上的裝備。

| 資料 | 用什麼保存 | 回答的問題 |
| --- | --- | --- |
| 選單 | `Vec` | 現在列出哪些候選裝備？ |
| 手持欄與披風欄 | 各一個 `Option<Gear>` | 這一欄是否有裝備？是哪件？ |
| 已學技能 | `HashSet<String>` | 玩家選過哪幾招？ |
| 角色目前的狀態 | `State` | 在站立、跳躍、死亡或重生中？ |

先用只記名字的短版本看看。候選清單原本有披風和草環。披風穿好後，選單拿掉它的名字，穿在身上的資料仍然能借來看。

```rust
fn main() {
    let mut choices = vec!["溫泉毛巾披風", "浮湯草環"];
    let cloak = Some(String::from(choices[0]));
    choices.remove(0);

    println!("選單剩 {}", choices[0]);
    match &cloak {
        Some(name) => println!("身上穿著 {name}"),
        None => println!("披風欄空著"),
    }
}
```

`match &cloak` 比對的是借來的值。配到 `Some(name)` 時，`name` 只借看裡面的文字，所以整個披風欄還能繼續用。

> ⚠️ 直覺陷阱
>
> 清單少了披風，容易把它和脫下披風當成同一件事。選單這裡只記候選名稱。要脫下披風，要去更新角色的披風欄。

---

## 讓狀態決定裝備何時生效

卡比巴拉跌下木橋後，遊戲先留下已選好的配置。站立與跳躍都能使用裝備防禦，死亡和重生中暫時沒有這項加成。

第 15 課用 `match` 一一處理狀態。同樣的做法可以用在裝備欄，`Some` 時借看裡面的裝備並讀出防禦，`None` 時交回 0。兩種狀態要做同一件事時，可以用 `|` 把兩個樣式並列。`State::Reviving(_)` 裡的底線表示這裡用不到秒數。

```rust
enum State {
    Standing,
    Jumping,
    Dead,
    Reviving(i32),
}

fn bonus(state: &State, cloak: &Option<i32>) -> i32 {
    match state {
        State::Standing | State::Jumping => match cloak {
            Some(defense) => *defense,
            None => 0,
        },
        State::Dead | State::Reviving(_) => 0,
    }
}

fn main() {
    let cloak = Some(4);
    println!("落下前 {}", bonus(&State::Jumping, &cloak));
    println!("重生中 {}", bonus(&State::Reviving(1), &cloak));
    println!("站起來後 {}", bonus(&State::Standing, &cloak));
}
```

這個短版本直接在披風欄放一個防禦數字。下一頁的角色欄位會保管整件裝備。

---

## 專案｜角色與配置表

補完同一份程式，讓卡比巴拉可以換裝和挑技能，也會在重生後接著用原先的配置。這次先讓玩家直接選招，技能的學習順序留到後面再做。

- `equip` 收下背包交來的裝備。欄名是「手上」或「披風」時，對該欄呼叫 `replace(gear)`，再用 `Ok` 包起它交回的舊欄位內容。`replace` 是 `Option` 的方法，會放進新值，並把原來的 `Some(舊裝備)` 或 `None` 交回，舊裝備就可以拿回背包。欄名無效時直接用 `Err(gear)` 把送來的裝備退回。
- `learn` 把選的技能名稱存進 `skills`。回想第 18 課，同一招重選時集合只存一份。
- `defense` 依上一頁的規則算加成。站立或跳躍時呼叫 `slot_defense` 讀出各欄的防禦再相加。死亡或重生中回傳 0。

`fall`、`start_revive` 和 `tick` 已寫好，供檢查依序呼叫。它們更新 `state`，裝備和技能仍留在原欄位。按 **Ctrl+R** 核對空欄、同欄換裝、錯誤欄位和重生前後的配置。

```exercise
use std::collections::HashSet;

struct Gear {
    name: String,
    defense: i32,
}

enum State {
    Standing,
    Jumping,
    Dead,
    Reviving(i32),
}

struct Player {
    state: State,
    hand: Option<Gear>,
    cloak: Option<Gear>,
    skills: HashSet<String>,
}

fn slot_defense(slot: &Option<Gear>) -> i32 {
    match slot {
        Some(gear) => gear.defense,
        None => 0,
    }
}

impl Player {
    fn equip(&mut self, slot: &str, gear: Gear) -> Result<Option<Gear>, Gear> {
        todo!()
    }

    fn learn(&mut self, skill: &str) {
        todo!()
    }

    fn defense(&self) -> i32 {
        todo!()
    }

    fn fall(&mut self) {
        self.state = State::Dead;
    }

    fn start_revive(&mut self) {
        self.state = State::Reviving(2);
    }

    fn tick(&mut self) {
        self.state = match self.state {
            State::Reviving(seconds) => {
                if seconds > 1 {
                    State::Reviving(seconds - 1)
                } else {
                    State::Standing
                }
            }
            State::Standing => State::Standing,
            State::Jumping => State::Jumping,
            State::Dead => State::Dead,
        };
    }
}
```

```check
fn gear(name: &str, defense: i32) -> Gear {
    Gear { name: String::from(name), defense: defense }
}

fn main() {
    let mut hero = Player {
        state: State::Standing, hand: None, cloak: None, skills: HashSet::new(),
    };
    assert_eq!(hero.defense(), 0);

    let first = hero.equip("手上", gear("橘之鏢", 1));
    assert_eq!(match first { Ok(None) => true, _ => false }, true);
    assert_eq!(hero.defense(), 1);

    let _first_cloak = hero.equip("披風", gear("溫泉毛巾披風", 4));
    assert_eq!(hero.defense(), 5);
    let swapped = hero.equip("披風", gear("慢游荷葉披風", 2));
    let old_name = match swapped {
        Ok(Some(old)) => old.name,
        _ => String::from(""),
    };
    assert_eq!(old_name, "溫泉毛巾披風");
    assert_eq!(hero.defense(), 3);

    let rejected = hero.equip("尾巴", gear("浮湯草環", 7));
    let returned_name = match rejected {
        Err(returned) => returned.name,
        _ => String::from(""),
    };
    assert_eq!(returned_name, "浮湯草環");
    assert_eq!(hero.defense(), 3);

    hero.learn("浮湯跳");
    hero.learn("浮湯跳");
    hero.learn("慢拍踏");
    hero.state = State::Jumping;
    assert_eq!(hero.defense(), 3);
    hero.fall();
    assert_eq!(hero.defense(), 0);
    hero.start_revive();
    hero.tick();
    assert_eq!(hero.defense(), 0);
    hero.tick();
    assert_eq!(hero.defense(), 3);
    assert_eq!(hero.skills.len(), 2);
    assert_eq!(hero.skills.contains("浮湯跳"), true);
    assert_eq!(hero.skills.contains("慢拍踏"), true);
    println!("卡比巴拉站起來了！防禦 {}，已學 {} 招", hero.defense(), hero.skills.len());
}
```

```solution
use std::collections::HashSet;

struct Gear {
    name: String,
    defense: i32,
}

enum State {
    Standing,
    Jumping,
    Dead,
    Reviving(i32),
}

struct Player {
    state: State,
    hand: Option<Gear>,
    cloak: Option<Gear>,
    skills: HashSet<String>,
}

fn slot_defense(slot: &Option<Gear>) -> i32 {
    match slot {
        Some(gear) => gear.defense,
        None => 0,
    }
}

impl Player {
    fn equip(&mut self, slot: &str, gear: Gear) -> Result<Option<Gear>, Gear> {
        match slot {
            "手上" => Ok(self.hand.replace(gear)),
            "披風" => Ok(self.cloak.replace(gear)),
            _ => Err(gear),
        }
    }

    fn learn(&mut self, skill: &str) {
        self.skills.insert(String::from(skill));
    }

    fn defense(&self) -> i32 {
        match self.state {
            State::Standing | State::Jumping => {
                slot_defense(&self.hand) + slot_defense(&self.cloak)
            }
            State::Dead | State::Reviving(_) => 0,
        }
    }

    fn fall(&mut self) {
        self.state = State::Dead;
    }

    fn start_revive(&mut self) {
        self.state = State::Reviving(2);
    }

    fn tick(&mut self) {
        self.state = match self.state {
            State::Reviving(seconds) => {
                if seconds > 1 {
                    State::Reviving(seconds - 1)
                } else {
                    State::Standing
                }
            }
            State::Standing => State::Standing,
            State::Jumping => State::Jumping,
            State::Dead => State::Dead,
        };
    }
}
```

---

## 帶得走的觀念

到這裡，你已經能用同一份角色資料記住卡比巴拉的裝備、技能和行動狀態，也能算出重生那一刻的防禦。

- 幾個值總要一起保存時，替每個欄位取個名字。只能選一種的情況，例如四種角色狀態，適合先列出所有選項。
- 遊戲常要分開表示「沒填」、「填了 0」和「填錯了」。先想清楚呼叫者需要知道哪一種結果，再決定怎麼保存。
- 需要按位置讀就用清單，需要按名字找就用查表，只問某項有沒有就用去重的集合。把挑選、轉換和合計寫成幾步，能逐段核對每一步的結果。

這些做法也能帶到其他程式語言。Rust 用 `struct` 和 `enum` 寫出資料的形狀，用 `Option` 與 `Result` 把有無與成敗寫進型別。編譯時會檢查 `match` 的分支是否涵蓋所有情況。走訪清單時，再用第 09、10 課的觀念辨認資料是借來看，還是已交給下一站。

試著口頭走一次「換披風 → 死亡 → 重生」。每個步驟改了哪一欄？何時只借來看？最後還能用哪幾招？
