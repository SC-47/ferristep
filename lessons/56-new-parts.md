## 新活動外觀需要回答哪些問題

卡比巴拉參加溫泉祭後解鎖「橘燈甘蔗劍」。這個部件只要讓畫面問到名稱，因此實作第 55 課的 `Appearance`。武器照樣透過 `AttackBonus` 回報加成，護符清單也可以繼續交給第 52 課的 `total_bonus`。

> ⚠️ 直覺陷阱
>
> 共同約定要符合呼叫者真的會做的事。若規定每種外觀都回傳攻擊加成，橘燈甘蔗劍就得填一個畫面用不到的數字。之後讀到這個數字的人，還可能以為換外觀就能改加成。

下方的外觀清單每格都用第 55 課的 `Box<dyn Appearance>`，兩個盒子可分別裝不同部件。選單沿用同一個迴圈呼叫 `label()`。按 **Ctrl+R** 確認舊款和新款都能顯示。

```rust
trait Appearance {
    fn label(&self) -> &str;
}

struct SugarcaneSwordLook;
impl Appearance for SugarcaneSwordLook {
    fn label(&self) -> &str { "甘蔗劍" }
}

struct FestivalLook;
impl Appearance for FestivalLook {
    fn label(&self) -> &str { "橘燈甘蔗劍" }
}

fn main() {
    let looks: Vec<Box<dyn Appearance>> = vec![
        Box::new(SugarcaneSwordLook),
        Box::new(FestivalLook),
    ];
    for look in &looks {
        println!("{}", look.label());
    }
}
```

---

## 讓舊存檔仍能找到原來的武器

第 48 課的離線存檔用四個編號，順序是武器、披風、技能和重生點。本課在尾端加一個可省略的外觀編號。讀到舊檔時，四個欄位照原本的順序解讀，外觀視為沒選。這樣可以沿用玩家已裝備的武器。

| 讀到的文字 | 應顯示的名稱 | 武器加成 |
| --- | --- | --- |
| `1,2,3,4` | 橘之鏢 | 8 |
| `1,2,3,4,1` | 甘蔗劍 | 8 |
| `1,2,3,4,2` | 橘燈甘蔗劍 | 8 |

範例把武器編號和外觀編號分開查。`Option<Box<dyn Appearance>>` 讓外觀欄位可存盒子，也可用 `None` 表示沒有幻化。從外觀或武器借看名稱時，沿用第 53 課的想法：畫面顯示的文字由目前裝備持有的部件提供。

---

## 專案｜幻化與自由配裝

在自己的 Cargo 遊戲專案把橘之鏢、溫泉毛巾披風和磁力技能各放在自己的欄位。用一個可省略的欄位保存武器外觀選擇，讀檔時用各自的編號找回裝備和外觀。手動換一把武器、選一招技能，再換外觀，核對畫面名稱、攻擊加成和已選技能。

用 `cargo test` 跑下面幾種案例。測試同時檢查畫面名稱與裝備加成，才能抓出幻化誤改武器的情形。

- 讀入四欄舊存檔，核對原名、武器加成、披風、技能和重生點。
- 讀入帶外觀的新存檔，在兩款外觀之間切換，再退回原樣。每次都檢查武器加成。
- 新增一款活動外觀，讓它實作 `Appearance` 並接上外觀編號，沿用原有的裝備計算。讀入有未知外觀編號的存檔時，回報讀取內容有誤。

---

## 自己試試

起始程式已把存檔文字解成四個必填編號和一個可省略的外觀編號。請實作 `FestivalLook` 的 `label()`，回傳「橘燈甘蔗劍」，再到 `restore_look` 讓編號 2 建立它。武器與其他欄位的處理已經接好。按 **Ctrl+R** 檢查舊檔、兩款外觀和退回原樣。

存檔的讀取程式沿用第 48 課切欄位的做法。`next_id` 是第 19 課用過的閉包寫法，呼叫一次就取出下一個必填欄位。`ok_or` 在缺少欄位時交回錯誤，`map_err` 統一數字讀不出來時的回報。`&'static str` 在這裡用來回傳寫在程式裡的固定錯誤文字，這些文字在程式執行期間一直可用。

```exercise
trait Appearance {
    fn label(&self) -> &str;
}

trait AttackBonus {
    fn attack_bonus(&self) -> i32;
}

struct SugarcaneSwordLook;
impl Appearance for SugarcaneSwordLook {
    fn label(&self) -> &str { "甘蔗劍" }
}

struct FestivalLook;
impl Appearance for FestivalLook {
    fn label(&self) -> &str {
        todo!()
    }
}

struct Weapon {
    name: String,
    sharpness: i32,
}

impl AttackBonus for Weapon {
    fn attack_bonus(&self) -> i32 { self.sharpness }
}

struct Loadout {
    weapon: Weapon,
    cape: u32,
    skill: u32,
    checkpoint: u32,
    look: Option<Box<dyn Appearance>>,
}

impl Loadout {
    fn display_name(&self) -> &str {
        match &self.look {
            Some(look) => look.label(),
            None => self.weapon.name.as_str(),
        }
    }
}

fn restore_look(id: u32) -> Result<Box<dyn Appearance>, &'static str> {
    match id {
        1 => Ok(Box::new(SugarcaneSwordLook)),
        2 => todo!(),
        _ => Err("未知外觀"),
    }
}

fn restore_weapon(id: u32) -> Result<Weapon, &'static str> {
    let (name, sharpness) = match id {
        1 => ("橘之鏢", 8),
        2 => ("嫩草短劍", 3),
        _ => return Err("未知武器"),
    };
    Ok(Weapon { name: String::from(name), sharpness })
}

fn parse_id(field: &str) -> Result<u32, &'static str> {
    field.parse().map_err(|_| "存檔格式錯誤")
}

fn read_loadout(text: &str) -> Result<Loadout, &'static str> {
    let mut fields = text.split(',');
    let mut next_id = || parse_id(fields.next().ok_or("存檔格式錯誤")?);
    let weapon = restore_weapon(next_id()?)?;
    let cape = next_id()?;
    let skill = next_id()?;
    let checkpoint = next_id()?;
    let look = match fields.next() {
        Some(field) => Some(restore_look(parse_id(field)?)?),
        None => None,
    };
    if fields.next().is_some() {
        return Err("存檔格式錯誤");
    }
    Ok(Loadout { weapon, cape, skill, checkpoint, look })
}
```

```check
fn main() {
    let mut old = read_loadout("1,2,3,4").unwrap();
    assert_eq!(old.display_name(), "橘之鏢");
    assert_eq!(old.weapon.attack_bonus(), 8);
    assert_eq!((old.cape, old.skill, old.checkpoint), (2, 3, 4));

    let sugarcane = read_loadout("1,2,3,4,1").unwrap();
    assert_eq!(sugarcane.display_name(), "甘蔗劍");
    assert_eq!(sugarcane.weapon.attack_bonus(), 8);

    old.look = Some(restore_look(2).unwrap());
    assert_eq!(old.display_name(), "橘燈甘蔗劍");
    assert_eq!(old.weapon.attack_bonus(), 8);

    let mut festival = read_loadout("2,6,7,9,2").unwrap();
    assert_eq!(festival.display_name(), "橘燈甘蔗劍");
    assert_eq!(festival.weapon.attack_bonus(), 3);
    assert_eq!((festival.cape, festival.skill, festival.checkpoint), (6, 7, 9));

    festival.look = None;
    assert_eq!(festival.display_name(), "嫩草短劍");
    assert_eq!(festival.weapon.attack_bonus(), 3);
    assert!(read_loadout("1,2,3,4,9").is_err());
}
```

```solution
trait Appearance {
    fn label(&self) -> &str;
}

trait AttackBonus {
    fn attack_bonus(&self) -> i32;
}

struct SugarcaneSwordLook;
impl Appearance for SugarcaneSwordLook {
    fn label(&self) -> &str { "甘蔗劍" }
}

struct FestivalLook;
impl Appearance for FestivalLook {
    fn label(&self) -> &str {
        "橘燈甘蔗劍"
    }
}

struct Weapon {
    name: String,
    sharpness: i32,
}

impl AttackBonus for Weapon {
    fn attack_bonus(&self) -> i32 { self.sharpness }
}

struct Loadout {
    weapon: Weapon,
    cape: u32,
    skill: u32,
    checkpoint: u32,
    look: Option<Box<dyn Appearance>>,
}

impl Loadout {
    fn display_name(&self) -> &str {
        match &self.look {
            Some(look) => look.label(),
            None => self.weapon.name.as_str(),
        }
    }
}

fn restore_look(id: u32) -> Result<Box<dyn Appearance>, &'static str> {
    match id {
        1 => Ok(Box::new(SugarcaneSwordLook)),
        2 => Ok(Box::new(FestivalLook)),
        _ => Err("未知外觀"),
    }
}

fn restore_weapon(id: u32) -> Result<Weapon, &'static str> {
    let (name, sharpness) = match id {
        1 => ("橘之鏢", 8),
        2 => ("嫩草短劍", 3),
        _ => return Err("未知武器"),
    };
    Ok(Weapon { name: String::from(name), sharpness })
}

fn parse_id(field: &str) -> Result<u32, &'static str> {
    field.parse().map_err(|_| "存檔格式錯誤")
}

fn read_loadout(text: &str) -> Result<Loadout, &'static str> {
    let mut fields = text.split(',');
    let mut next_id = || parse_id(fields.next().ok_or("存檔格式錯誤")?);
    let weapon = restore_weapon(next_id()?)?;
    let cape = next_id()?;
    let skill = next_id()?;
    let checkpoint = next_id()?;
    let look = match fields.next() {
        Some(field) => Some(restore_look(parse_id(field)?)?),
        None => None,
    };
    if fields.next().is_some() {
        return Err("存檔格式錯誤");
    }
    Ok(Loadout { weapon, cape, skill, checkpoint, look })
}
```

---

## 帶得走的觀念

先寫下呼叫者需要的行為，再讓各部件決定如何完成。把各有用途的部件放進不同欄位，就能只換掉其中一件。卡比巴拉換上橘燈甘蔗劍時，畫面換了名稱，結算仍向手上的武器詢問攻擊加成。擴充網站的通知方式或資料分析的呈現方式時，也能讓新部件接上既有流程，再測試原有行為。

Rust 用 trait 寫下行為約定，用泛型讓不同型別使用同一套步驟，用 `Box<dyn Trait>` 讓欄位接上不同實作。生命週期描述借用關係，`Box` 和 `Rc` 則把獨有與共用的保管方式寫進型別。資料需要共用又可修改時，可以透過 `RefCell` 短暫借改，由程式在執行時檢查借用。
