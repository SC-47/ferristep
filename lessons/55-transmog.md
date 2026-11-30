## 武器加成與畫面外觀各有一個欄位

**組合**就是用欄位把各管一件事的部件接在一起。武器欄位回答攻擊加成，外觀欄位回答顯示名稱。橘之鏢可以在畫面上看起來像甘蔗劍，武器仍然是橘之鏢。

`dyn Appearance` 表示透過 `Appearance` 這個 trait 使用一個值，程式跑到呼叫時才依實際部件找方法。這樣使用的值叫作 **trait 物件**。`Box<dyn Appearance>` 負責保管部件，讓同一欄可以收下甘蔗劍外觀或其他實作 `Appearance` 的型別。呼叫端只需要 `label()`。

`struct OrangeDart;` 宣告沒有欄位的結構，可直接用 `OrangeDart` 建立一個值。外觀部件也能用同樣寫法。看看兩個欄位各用哪個方法，再按 **Ctrl+R**。

```rust
trait AttackBonus {
    fn attack_bonus(&self) -> i32;
}

trait Appearance {
    fn label(&self) -> &str;
}

struct OrangeDart;
impl AttackBonus for OrangeDart {
    fn attack_bonus(&self) -> i32 { 8 }
}

struct SugarcaneSwordLook;
impl Appearance for SugarcaneSwordLook {
    fn label(&self) -> &str { "甘蔗劍" }
}

struct EquippedWeapon {
    weapon: OrangeDart,
    look: Box<dyn Appearance>,
}

fn main() {
    let gear = EquippedWeapon {
        weapon: OrangeDart,
        look: Box::new(SugarcaneSwordLook),
    };
    let label = gear.look.label();
    let bonus = gear.weapon.attack_bonus();
    println!("外觀：{label}，攻擊 +{bonus}");
}
```

---

## 換一件部件，沿用同一個方法

畫面透過 `label()` 取得外觀名稱。`&self` 是唯一的輸入借用，因此 Rust 自動把回傳的 `&str` 和借看的部件連起來。

第 52 課的 `Slot<T>` 建好後就固定了欄位的具體型別，例如 `Slot<SugarcaneSwordLook>` 固定裝甘蔗劍外觀。`Box<dyn Appearance>` 則以同一個欄位型別保管各種外觀。換進另一款時，新的盒子接手該欄位，下一次 `label()` 就由新部件回答。

> ⚠️ 直覺陷阱
>
> 幻化規則只更新外觀欄位。如果把攻擊點數也放在外觀裡，玩家換個樣子就會改變傷害。武器的攻擊規則由武器保管，技能仍由技能欄位與技能規則管理。

---

## 自己試試

完成 `apply_look`，把收到的外觀盒子放進 `look` 欄位。檢查會讓同一把武器先用甘蔗劍外觀，再用橘皮甘蔗劍外觀，並核對每次的加成。兩種外觀都由呼叫者傳入。

```exercise
trait AttackBonus {
    fn attack_bonus(&self) -> i32;
}

trait Appearance {
    fn label(&self) -> &str;
}

struct Weapon {
    sharpness: i32,
}

impl AttackBonus for Weapon {
    fn attack_bonus(&self) -> i32 { self.sharpness }
}

struct EquippedWeapon {
    weapon: Weapon,
    look: Box<dyn Appearance>,
}

impl EquippedWeapon {
    fn apply_look(&mut self, look: Box<dyn Appearance>) {
        todo!()
    }
}
```

```check
struct SugarcaneSwordLook;
impl Appearance for SugarcaneSwordLook {
    fn label(&self) -> &str { "甘蔗劍" }
}

struct OrangePeelLook;
impl Appearance for OrangePeelLook {
    fn label(&self) -> &str { "橘皮甘蔗劍" }
}

fn main() {
    for sharpness in [3, 8] {
        let mut gear = EquippedWeapon {
            weapon: Weapon { sharpness },
            look: Box::new(OrangePeelLook),
        };
        gear.apply_look(Box::new(SugarcaneSwordLook));
        assert_eq!(gear.look.label(), "甘蔗劍");
        assert_eq!(gear.weapon.attack_bonus(), sharpness);

        gear.apply_look(Box::new(OrangePeelLook));
        assert_eq!(gear.look.label(), "橘皮甘蔗劍");
        assert_eq!(gear.weapon.attack_bonus(), sharpness);
    }
}
```

```solution
trait AttackBonus {
    fn attack_bonus(&self) -> i32;
}

trait Appearance {
    fn label(&self) -> &str;
}

struct Weapon {
    sharpness: i32,
}

impl AttackBonus for Weapon {
    fn attack_bonus(&self) -> i32 { self.sharpness }
}

struct EquippedWeapon {
    weapon: Weapon,
    look: Box<dyn Appearance>,
}

impl EquippedWeapon {
    fn apply_look(&mut self, look: Box<dyn Appearance>) {
        self.look = look;
    }
}
```

在自己的 Cargo 專案分開測試換裝與幻化。換裝把武器換成不同加成的一件，幻化只叫 `apply_look`。比較兩次測試預期有哪些欄位會改。
